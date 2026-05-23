# Deferred Deletion Module

Production-like библиотека на C++20 для защищённого отложенного удаления документов в DMS.

Когда пользователь DMS удаляет документ, файл не удаляется физически сразу. Он переносится в защищённое хранилище отложенного удаления, метаданные записываются в PostgreSQL, а операция фиксируется в журнале. В течение retention period, по умолчанию 7 дней, документ можно восстановить. После истечения срока хранения файл удаляется асинхронным сервисом очистки.

## Требования

- компилятор с поддержкой C++20;
- CMake 3.20+;
- PostgreSQL;
- libpqxx;
- GoogleTest для unit-тестов.

## Сборка

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

Если требуется собрать только библиотеку:

```bash
cmake -S . -B build -DDEFERRED_DELETE_BUILD_TESTS=OFF
cmake --build build
```

Если в окружении нет development-пакетов PostgreSQL/libpqxx, можно отключить PostgreSQL-адаптер и собрать core-часть библиотеки или unit-тесты с fake-реализациями:

```bash
cmake -S . -B build -DDEFERRED_DELETE_ENABLE_POSTGRES=OFF
cmake --build build
```

## База Данных

Создание базы и применение схемы:

```bash
createdb dms
psql "postgresql://dms_user:secret@localhost:5432/dms" -f sql/schema.sql
```

Основная таблица:

```sql
deleted_files(
    id UUID PRIMARY KEY,
    original_path TEXT,
    storage_path TEXT,
    deleted_at TIMESTAMP,
    expires_at TIMESTAMP,
    restored BOOLEAN,
    file_size BIGINT
)
```

## Интеграция С DMS

```cpp
#include "deferred_delete/Api.hpp"

using namespace deferred_delete;

ModuleConfig config;
config.storageRoot = "/var/lib/dms/deferred-delete";
config.logFilePath = "/var/log/dms/deferred-delete.log";
config.allowedRoots = {"/srv/dms/documents"};
config.retentionPeriod = std::chrono::hours{24 * 7};
config.postgres.connectionString = "postgresql://dms_user:secret@localhost:5432/dms";
config.cleanup.autoStart = true;

auto module = CreatePostgresBackedModule(config);
auto fileId = module->SoftDelete("/srv/dms/documents/report.pdf");
module->RestoreFile(fileId);
auto deletedFiles = module->GetDeletedFiles();
```

## Публичный API

- `SoftDelete(filePath)` валидирует путь, переносит файл в защищённое хранилище, сохраняет метаданные и возвращает UUID.
- `RestoreFile(fileId)` восстанавливает ранее удалённый файл по исходному пути.
- `PurgeExpiredFiles()` физически удаляет файлы с истёкшим сроком хранения и удаляет их метаданные.
- `GetDeletedFiles()` возвращает список активных, ещё не восстановленных soft-deleted файлов.

## Механизмы Безопасности И Надёжности

- нормализация путей и проверка whitelist допустимых директорий;
- запрет удаления системных директорий;
- перенос через `std::filesystem::rename`;
- fallback `copy_file + remove`, если `rename` невозможен;
- retry-обёртки для PostgreSQL и файловых операций;
- rollback переноса файла, если сохранение метаданных в БД завершилось ошибкой;
- фоновый cleanup service с безопасным RAII-завершением;
- dependency injection для unit-тестирования.

## Документация

- архитектура: `docs/architecture.md`;
- UML: `docs/uml.puml`;
- SQL-схема: `sql/schema.sql`;
- пример интеграции с DMS: `examples/dms_integration.cpp`.
