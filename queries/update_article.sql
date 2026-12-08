UPDATE articles
SET content = :content,
    source_filename = :source_filename
WHERE node_id = :id;
