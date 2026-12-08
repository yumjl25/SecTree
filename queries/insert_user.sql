INSERT INTO users (
    login,
    salt,
    password_hash,
    iterations
)
VALUES (
    :login,
    :salt,
    :password_hash,
    :iterations
)
RETURNING id;
