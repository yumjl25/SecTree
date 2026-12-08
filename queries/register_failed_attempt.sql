UPDATE users
SET failed_attempts =
    CASE
        WHEN locked_until <= now() THEN 1
        ELSE failed_attempts + 1
    END,
    locked_until =
    CASE
        WHEN locked_until <= now() THEN NULL
        WHEN failed_attempts + 1 >= 5
            THEN now() + INTERVAL '5 minutes'
        ELSE NULL
    END
WHERE id = :id
  AND (locked_until IS NULL OR locked_until <= now());
