UPDATE users
SET salt = :salt,
    password_hash = :password_hash,
    iterations = :iterations,
    failed_attempts = 0,
    locked_until = NULL
WHERE id = :id;
