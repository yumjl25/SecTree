SELECT id,
       event_time,
       actor,
       action,
       node_id,
       result,
       prev_hash,
       entry_hash
FROM audit_log
ORDER BY id;
