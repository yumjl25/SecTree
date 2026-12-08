SELECT id,
       login,
       salt,
       password_hash,
       iterations,
       failed_attempts,
       locked_until
FROM users
WHERE login = :login;
