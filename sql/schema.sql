CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

CREATE TABLE IF NOT EXISTS deleted_files (
    id UUID PRIMARY KEY,
    original_path TEXT NOT NULL,
    storage_path TEXT NOT NULL,
    deleted_at TIMESTAMP NOT NULL,
    expires_at TIMESTAMP NOT NULL,
    restored BOOLEAN NOT NULL DEFAULT FALSE,
    file_size BIGINT NOT NULL CHECK (file_size >= 0)
);

CREATE INDEX IF NOT EXISTS idx_deleted_files_active
    ON deleted_files (restored, deleted_at DESC);

CREATE INDEX IF NOT EXISTS idx_deleted_files_expired
    ON deleted_files (restored, expires_at);
