#!/bin/bash

set -e

psql -v ON_ERROR_STOP=1 \
    --username "$POSTGRES_USER" \
    --dbname "$POSTGRES_DB" \
    -f /docker-entrypoint-initdb.d/02-roles.sql

psql -v ON_ERROR_STOP=1 \
    --username "$POSTGRES_USER" \
    --dbname "$POSTGRES_DB" \
    --set=author_password="$DB_AUTHOR_PASSWORD" \
    --set=reader_password="$DB_READER_PASSWORD" <<'SQL'

ALTER ROLE sectree_author
    PASSWORD :'author_password';

ALTER ROLE sectree_reader
    PASSWORD :'reader_password';

SQL