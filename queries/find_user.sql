SELECT id,
       login,
       salt,
       password_hash,
       iterations,
       failed_attempts,
       locked_until,
       COALESCE(locked_until > LOCALTIMESTAMP, FALSE)
FROM users
WHERE login = :login;
