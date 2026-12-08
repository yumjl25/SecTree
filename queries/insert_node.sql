INSERT INTO nodes (parent_id, node_type, title)
VALUES (:parent, :type, :title)
RETURNING id;
