SELECT node_id
FROM articles
WHERE search_vector @@ plainto_tsquery('russian', :text)
ORDER BY node_id;
