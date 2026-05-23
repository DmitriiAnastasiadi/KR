#include "Fakes.hpp"

#include "deferred_delete/Api.hpp"
#include "deferred_delete/Exceptions.hpp"
#include "deferred_delete/core/DefaultRetentionPolicy.hpp"
#include "deferred_delete/validation/PathValidator.hpp"

#include <gtest/gtest.h>

#include <fstream>
#include <future>

namespace deferred_delete::test {
namespace {

class TempWorkspace {
public:
    TempWorkspace()
        : root_(std::filesystem::temp_directory_path() / ("deferred_delete_test_" + GenerateName())) {
        std::filesystem::create_directories(docs());
        std::filesystem::create_directories(storage());
    }

    ~TempWorkspace() {
        std::error_code error;
        std::filesystem::remove_all(root_, error);
    }

    std::filesystem::path docs() const { return root_ / "docs"; }
    std::filesystem::path storage() const { return root_ / "storage"; }
    std::filesystem::path file(const std::string& name) const { return docs() / name; }

private:
    static std::string GenerateName() {
        return std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    }

    std::filesystem::path root_;
};

void WriteFile(const std::filesystem::path& path, const std::string& content = "payload") {
    std::ofstream stream(path, std::ios::binary);
    stream << content;
}

struct TestModule {
    TempWorkspace workspace;
    ModuleConfig config;
    std::shared_ptr<FakeDeletedFileRepository> repository;
    std::shared_ptr<MemoryLogger> logger;
    std::unique_ptr<DeferredDeletionModule> module;

    explicit TestModule(std::chrono::hours retention = std::chrono::hours{24 * 7}) {
        config.storageRoot = workspace.storage();
        config.allowedRoots = {workspace.docs()};
        config.retentionPeriod = retention;
        config.fileRetry.maxAttempts = 1;
        repository = std::make_shared<FakeDeletedFileRepository>();
        logger = std::make_shared<MemoryLogger>();
        ModuleDependencies dependencies{
            repository,
            std::make_shared<FakeFileSystem>(config.fileRetry),
            logger,
            std::make_shared<PathValidator>(config.allowedRoots),
            std::make_shared<DefaultRetentionPolicy>(config.retentionPeriod)
        };
        module = std::make_unique<DeferredDeletionModule>(config, std::move(dependencies));
    }
};

} // namespace

TEST(DeferredDeletionTests, SoftDeleteMovesFileAndStoresMetadata) {
    TestModule fixture;
    const auto path = fixture.workspace.file("doc.txt");
    WriteFile(path);

    const auto id = fixture.module->SoftDelete(path);
    const auto metadata = fixture.repository->FindById(id);

    ASSERT_TRUE(metadata.has_value());
    EXPECT_FALSE(std::filesystem::exists(path));
    EXPECT_TRUE(std::filesystem::exists(metadata->storagePath));
    EXPECT_EQ(metadata->originalPath, std::filesystem::absolute(path).lexically_normal());
    EXPECT_FALSE(metadata->restored);
}

TEST(DeferredDeletionTests, RestoreFileMovesFileBackAndMarksRestored) {
    TestModule fixture;
    const auto path = fixture.workspace.file("restore.txt");
    WriteFile(path, "content");

    const auto id = fixture.module->SoftDelete(path);
    fixture.module->RestoreFile(id);
    const auto metadata = fixture.repository->FindById(id);

    ASSERT_TRUE(metadata.has_value());
    EXPECT_TRUE(metadata->restored);
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_FALSE(std::filesystem::exists(metadata->storagePath));
}

TEST(DeferredDeletionTests, RepeatedRestoreThrowsConflict) {
    TestModule fixture;
    const auto path = fixture.workspace.file("once.txt");
    WriteFile(path);

    const auto id = fixture.module->SoftDelete(path);
    fixture.module->RestoreFile(id);

    EXPECT_THROW(fixture.module->RestoreFile(id), ConflictException);
}

TEST(DeferredDeletionTests, DeletingMissingFileThrowsNotFound) {
    TestModule fixture;

    EXPECT_THROW(fixture.module->SoftDelete(fixture.workspace.file("missing.txt")), NotFoundException);
}

TEST(DeferredDeletionTests, PurgeExpiredFilesRemovesFileAndMetadata) {
    TestModule fixture(std::chrono::hours{-1});
    const auto path = fixture.workspace.file("expired.txt");
    WriteFile(path);

    const auto id = fixture.module->SoftDelete(path);
    const auto metadata = fixture.repository->FindById(id);
    ASSERT_TRUE(metadata.has_value());

    EXPECT_EQ(fixture.module->PurgeExpiredFiles(), 1U);
    EXPECT_FALSE(std::filesystem::exists(metadata->storagePath));
    EXPECT_FALSE(fixture.repository->FindById(id).has_value());
}

TEST(DeferredDeletionTests, PostgreSqlErrorRollsBackFileMove) {
    TestModule fixture;
    const auto path = fixture.workspace.file("db_error.txt");
    WriteFile(path);
    fixture.repository->FailNextSave();

    EXPECT_THROW(fixture.module->SoftDelete(path), StorageException);
    EXPECT_TRUE(std::filesystem::exists(path));
    EXPECT_EQ(fixture.repository->Size(), 0U);
}

TEST(DeferredDeletionTests, PathTraversalOutsideWhitelistIsRejected) {
    TestModule fixture;
    const auto outside = fixture.workspace.storage() / ".." / "outside.txt";

    EXPECT_THROW(fixture.module->SoftDelete(outside), ValidationException);
}

TEST(DeferredDeletionTests, ConcurrentDeleteRequestsDoNotCorruptMetadata) {
    TestModule fixture;
    constexpr int fileCount = 8;
    std::vector<std::future<FileId>> futures;

    for (int i = 0; i < fileCount; ++i) {
        const auto path = fixture.workspace.file("concurrent_" + std::to_string(i) + ".txt");
        WriteFile(path);
        futures.push_back(std::async(std::launch::async, [&fixture, path] {
            return fixture.module->SoftDelete(path);
        }));
    }

    for (auto& future : futures) {
        EXPECT_FALSE(future.get().empty());
    }

    EXPECT_EQ(fixture.module->GetDeletedFiles().size(), static_cast<std::size_t>(fileCount));
}

TEST(DeferredDeletionTests, ConcurrentRestoreOnlyOneSucceeds) {
    TestModule fixture;
    const auto path = fixture.workspace.file("race_restore.txt");
    WriteFile(path);
    const auto id = fixture.module->SoftDelete(path);

    auto restore = [&] {
        try {
            fixture.module->RestoreFile(id);
            return true;
        } catch (const ConflictException&) {
            return false;
        }
    };

    auto first = std::async(std::launch::async, restore);
    auto second = std::async(std::launch::async, [&] {
        try {
            fixture.module->RestoreFile(id);
            return true;
        } catch (const ConflictException&) {
            return false;
        }
    });

    const auto successCount = static_cast<int>(first.get()) + static_cast<int>(second.get());
    EXPECT_EQ(successCount, 1);
}

} // namespace deferred_delete::test
