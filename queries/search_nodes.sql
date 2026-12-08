SELECT id
FROM nodes
WHERE title ILIKE :pattern
ORDER BY id;
