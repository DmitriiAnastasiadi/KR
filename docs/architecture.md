# Архитектура

## 1. Общая Архитектура

Модуль реализован как независимая backend-библиотека на C++20, которую DMS подключает через публичный API `IDeferredDeletionModule`.

Слои системы:

- API: стабильный facade для интеграции с DMS.
- Core: orchestration сценариев soft delete, restore и purge.
- Storage: repository layer поверх PostgreSQL и libpqxx.
- FileSystem: безопасные кроссплатформенные операции на базе `std::filesystem`.
- Logging: потокобезопасное файловое логирование с уровнями INFO, WARNING и ERROR.
- CleanupService: асинхронный worker, который периодически удаляет expired files.
- Validation: нормализация путей, whitelist-проверки и защита от удаления системных директорий.
- Tests: unit-тесты с fake-реализациями, внедряемыми через dependency injection.

Core-слой зависит только от интерфейсов. Благодаря этому unit-тесты могут заменять PostgreSQL и реальную файловую систему на контролируемые fake-компоненты.

## 2. Структура Проекта

```text
.
├── CMakeLists.txt
├── README.md
├── docs
│   ├── architecture.md
│   └── uml.puml
├── examples
│   └── dms_integration.cpp
├── include/deferred_delete
│   ├── Api.hpp
│   ├── Config.hpp
│   ├── Exceptions.hpp
│   ├── Models.hpp
│   ├── cleanup/CleanupService.hpp
│   ├── core
│   ├── filesystem
│   ├── logging
│   ├── storage
│   ├── util
│   └── validation
├── sql
│   └── schema.sql
├── src
│   ├── api
│   ├── cleanup
│   ├── core
│   ├── filesystem
│   ├── logging
│   ├── storage
│   ├── util
│   └── validation
└── tests
    ├── DeferredDeletionTests.cpp
    ├── FakeDeletedFileRepository.cpp
    ├── FakeFileSystem.cpp
    ├── Fakes.hpp
    └── MemoryLogger.cpp
```

## 3. Интерфейсы

`IDeferredDeletionModule` предоставляет DMS следующие операции:

- `SoftDelete(filePath) -> FileId`
- `RestoreFile(fileId)`
- `PurgeExpiredFiles() -> count`
- `GetDeletedFiles() -> vector<DeletedFileMetadata>`

Основные core-абстракции:

- `IDeletedFileRepository`
- `IFileSystem`
- `ILogger`
- `IPathValidator`
- `IRetentionPolicy`

Эти интерфейсы отделяют бизнес-логику от PostgreSQL, файловой системы, логирования и политики хранения.

## 4. Реализация

`DeferredDeletionOrchestrator` содержит бизнес-сценарии модуля. Мутирующие операции сериализуются через `std::mutex`, чтобы исключить race conditions между удалением, восстановлением и очисткой одного и того же защищённого хранилища.

Поток выполнения `SoftDelete`:

1. Нормализовать и валидировать путь.
2. Проверить, что файл существует, является regular file и доступен для чтения.
3. Сгенерировать UUID.
4. Рассчитать `expires_at` через retention policy.
5. Перенести файл в protected storage.
6. Сохранить метаданные в PostgreSQL.
7. Записать log entry.

Поток выполнения `RestoreFile`:

1. Загрузить metadata по `fileId`.
2. Отклонить запрос, если файл уже был восстановлен.
3. Валидировать исходный путь.
4. Перенести файл из protected storage обратно на исходное место.
5. Обновить metadata, выставив `restored = true`.
6. Записать log entry.

Поток выполнения `PurgeExpiredFiles`:

1. Найти metadata для файлов, у которых истёк retention period.
2. Физически удалить файл из protected storage.
3. Удалить metadata из PostgreSQL.
4. Записать результат очистки в log.

## 5. Интеграция С PostgreSQL

`PostgresDeletedFileRepository` использует транзакции libpqxx:

- `pqxx::work` для операций записи;
- `pqxx::read_transaction` для операций чтения;
- retry-обёртку для временных ошибок БД.

Пример подключения:

```cpp
ModuleConfig config;
config.postgres.connectionString =
    "postgresql://dms_user:secret@localhost:5432/dms";
auto module = CreatePostgresBackedModule(config);
```

Инициализация схемы:

```bash
psql "postgresql://dms_user:secret@localhost:5432/dms" -f sql/schema.sql
```

## 6. Многопоточность

`CleanupService` работает в фоновом `std::thread`. Он периодически вызывает `PurgeExpiredFiles()` и не блокирует request-потоки DMS.

Потокобезопасность:

- mutating workflows в core защищены `std::mutex`;
- fake repository и logger также защищены `std::mutex`;
- состояние cleanup worker хранится в `std::atomic_bool`;
- деструктор сервиса останавливает поток и выполняет `join()` по принципу RAII.

## 7. Unit-Тесты

Тесты покрывают:

- успешный soft delete;
- восстановление файла;
- повторное восстановление и конфликт состояния;
- удаление несуществующего файла;
- purge expired files;
- имитацию ошибки PostgreSQL и rollback переноса файла;
- path traversal за пределы whitelist;
- конкурентные delete-запросы;
- race condition при конкурентном restore.

## 8. Использованные Паттерны

- Repository: `IDeletedFileRepository` скрывает детали PostgreSQL.
- Facade: `IDeferredDeletionModule` является единой точкой входа для DMS.
- Strategy: `IRetentionPolicy` позволяет заменить правило расчёта retention period.
- Dependency Injection: core-зависимости передаются через интерфейсы.
- Factory: `CreatePostgresBackedModule` собирает production-конфигурацию модуля.
- RAII: файловые потоки, транзакции, threads и время жизни модуля управляются через области видимости.

## 9. Соответствие SOLID

- Single Responsibility: каждый слой отвечает за отдельную часть системы.
- Open/Closed: новые repositories, validators и retention policies добавляются через интерфейсы.
- Liskov Substitution: fake- и production-реализации взаимозаменяемы.
- Interface Segregation: контракты для storage, filesystem, logging и validation разделены.
- Dependency Inversion: core-логика зависит от абстракций, а не от PostgreSQL/libpqxx напрямую.

## 10. Потоки Данных

Основной поток soft delete / restore:

```text
DMS
  -> API Facade
  -> Core Orchestrator
  -> Validation
  -> FileSystem protected storage
  -> Repository PostgreSQL metadata
  -> Logger audit trail
```

Поток автоматической очистки:

```text
CleanupService thread
  -> Core PurgeExpiredFiles
  -> Repository FindExpired
  -> FileSystem RemoveFile
  -> Repository DeleteById
  -> Logger
```
