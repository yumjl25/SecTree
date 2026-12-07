DO $$
BEGIN
    IF NOT EXISTS (
        SELECT 1 FROM pg_roles
        WHERE rolname = 'sectree_author'
    ) THEN
        CREATE ROLE sectree_author LOGIN;
    END IF;

    IF NOT EXISTS (
        SELECT 1 FROM pg_roles
        WHERE rolname = 'sectree_reader'
    ) THEN
        CREATE ROLE sectree_reader LOGIN;
    END IF;
END
$$;

ALTER ROLE sectree_author
    NOSUPERUSER NOCREATEDB NOCREATEROLE
    NOREPLICATION NOBYPASSRLS;

ALTER ROLE sectree_reader
    NOSUPERUSER NOCREATEDB NOCREATEROLE
    NOREPLICATION NOBYPASSRLS;

REVOKE CREATE ON SCHEMA public FROM PUBLIC;

GRANT USAGE ON SCHEMA public
TO sectree_author, sectree_reader;

REVOKE ALL PRIVILEGES ON ALL TABLES
IN SCHEMA public
FROM sectree_author, sectree_reader;

REVOKE ALL PRIVILEGES ON ALL SEQUENCES
IN SCHEMA public
FROM sectree_author, sectree_reader;

-- Права автора на материалы

GRANT SELECT, INSERT, UPDATE, DELETE
ON nodes, articles
TO sectree_author;

GRANT SELECT, INSERT, UPDATE
ON users
TO sectree_author;

GRANT SELECT, INSERT
ON audit_log
TO sectree_author;

GRANT USAGE
ON SEQUENCE
    users_id_seq,
    nodes_id_seq,
    audit_log_id_seq
TO sectree_author;

GRANT SELECT
ON nodes, articles
TO sectree_reader;