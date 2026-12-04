SELECT n.id
FROM nodes n
LEFT JOIN articles a ON a.node_id = n.id
WHERE n.title ILIKE :title OR a.content ILIKE :content
ORDER BY n.id;