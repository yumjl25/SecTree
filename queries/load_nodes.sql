SELECT
    n.id,
    n.parent_id,
    n.node_type,
    n.title,
    a.source_filename,
    n.node_hash,
    n.created_at,
    n.updated_at
FROM nodes n
LEFT JOIN articles a ON a.node_id = n.id
ORDER BY n.id;
