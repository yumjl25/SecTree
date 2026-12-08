INSERT INTO audit_log (
    event_time,
    actor,
    action,
    node_id,
    result,
    prev_hash,
    entry_hash
)
VALUES (
    :event_time,
    :actor,
    :action,
    :node_id,
    :result,
    :prev_hash,
    :entry_hash
);
