UPDATE nodes
SET title = :title, parent_id = :parent, updated_at = now()
WHERE id = :id;
