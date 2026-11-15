-- Пользователи (автор)
CREATE TABLE users (
    id              SERIAL PRIMARY KEY,
    login           VARCHAR(64) NOT NULL UNIQUE,
    salt            BYTEA NOT NULL,
    password_hash   BYTEA NOT NULL,
    iterations      INTEGER NOT NULL,
    failed_attempts INTEGER NOT NULL DEFAULT 0,
    locked_until    TIMESTAMP,
    created_at      TIMESTAMP NOT NULL DEFAULT now()
);

-- Узлы дерева: section, subsection, article
CREATE TABLE nodes (
    id         SERIAL PRIMARY KEY,
    parent_id  INTEGER REFERENCES nodes(id) ON DELETE CASCADE,
    node_type  VARCHAR(16) NOT NULL
               CHECK (node_type IN ('section', 'subsection', 'article')),
    title      VARCHAR(256) NOT NULL CHECK (length(trim(title)) > 0),
    created_at TIMESTAMP NOT NULL DEFAULT now(),
    updated_at TIMESTAMP NOT NULL DEFAULT now(),
    node_hash  CHAR(64)
);

-- Одинаковых названий у одного родителя быть не может
CREATE UNIQUE INDEX nodes_unique_title
    ON nodes (COALESCE(parent_id, 0), lower(title));

-- Тексты статей и данные для полнотекстового поиска
CREATE TABLE articles (
    node_id         INTEGER PRIMARY KEY REFERENCES nodes(id) ON DELETE CASCADE,
    content         TEXT NOT NULL DEFAULT '',
    source_filename VARCHAR(255),
    search_vector   TSVECTOR GENERATED ALWAYS AS
                    (to_tsvector('russian', coalesce(content, ''))) STORED
);
CREATE INDEX articles_search_idx ON articles USING GIN (search_vector);

-- Журнал аудита (только добавление записей)
CREATE TABLE audit_log (
    id         BIGSERIAL PRIMARY KEY,
    event_time TIMESTAMP NOT NULL DEFAULT now(),
    actor      VARCHAR(64) NOT NULL,
    action     VARCHAR(64) NOT NULL,
    node_id    INTEGER,
    result     VARCHAR(32) NOT NULL,
    prev_hash  CHAR(64),
    entry_hash CHAR(64) NOT NULL
);

CREATE FUNCTION audit_log_protect() RETURNS trigger AS $$
BEGIN
    RAISE EXCEPTION 'audit_log: изменение и удаление записей запрещено';
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER audit_log_no_change
    BEFORE UPDATE OR DELETE ON audit_log
    FOR EACH ROW EXECUTE FUNCTION audit_log_protect();