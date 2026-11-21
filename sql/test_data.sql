INSERT INTO nodes (parent_id, node_type, title) VALUES
  (NULL, 'section', 'Криптография'),
  (NULL, 'section', 'Сетевая безопасность');
INSERT INTO nodes (parent_id, node_type, title) VALUES
  (1, 'subsection', 'Симметричное шифрование'),
  (1, 'subsection', 'Асимметричное шифрование'),
  (2, 'subsection', 'Межсетевые экраны');
INSERT INTO nodes (parent_id, node_type, title) VALUES
  (3, 'article', 'AES'),
  (3, 'article', 'Кузнечик (ГОСТ 34.12)'),
  (2, 'article', 'Основы VPN');
INSERT INTO articles (node_id, content) VALUES
  (6, 'AES – симметричный блочный шифр, принятый в качестве стандарта.'),
  (7, 'Кузнечик – блочный шифр, описанный в ГОСТ 34.12.'),
  (8, 'VPN создаёт защищённый канал поверх незащищённой сети.');