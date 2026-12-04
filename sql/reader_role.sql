CREATE ROLE sectree_reader LOGIN;

GRANT CONNECT ON DATABASE sectree TO sectree_reader;

GRANT USAGE ON SCHEMA public TO sectree_reader;

GRANT SELECT ON TABLE nodes, articles TO sectree_reader;