CREATE TABLE IF NOT EXISTS test_records (
    test_id INTEGER PRIMARY KEY NOT NULL,
    time_stamp TEXT NOT NULL,
    method_id TEXT,
    test_type TEXT,
    inst_serial_num TEXT,
    sw_version_num TEXT,
    chemistry_unit INTEGER
);
CREATE INDEX IF NOT EXISTS idx_test_records_test_id ON test_records(test_id);

CREATE TABLE IF NOT EXISTS chemistry (
    test_id INTEGER NOT NULL,
    element_name TEXT NOT NULL,
    concentration REAL NOT NULL,
    error REAL NOT NULL,
    is_detected INTEGER NOT NULL,
    FOREIGN KEY (test_id) REFERENCES test_records(test_id)
);
CREATE INDEX IF NOT EXISTS idx_chemistry_test_id_element_name ON chemistry(test_id, element_name);

CREATE TABLE IF NOT EXISTS grade_match (
    test_id INTEGER NOT NULL,
    grade_name TEXT NOT NULL,
    match_num REAL NOT NULL,
    match_message TEXT,
    FOREIGN KEY (test_id) REFERENCES test_records(test_id)
);
CREATE INDEX IF NOT EXISTS idx_grade_match_test_id_grade_name ON grade_match(test_id, grade_name);

CREATE TABLE IF NOT EXISTS pass_fail (
    test_id INTEGER NOT NULL,
    passed INTEGER NOT NULL,
    grade_name TEXT NOT NULL,
    match_num REAL NOT NULL,
    FOREIGN KEY (test_id) REFERENCES test_records(test_id)
);
CREATE INDEX IF NOT EXISTS idx_pass_fail_test_id_grade_name ON pass_fail(test_id, grade_name);

CREATE TABLE IF NOT EXISTS notes (
    test_id INTEGER NOT NULL,
    id INTEGER NOT NULL,
    label TEXT NOT NULL,
    content TEXT,
    FOREIGN KEY (test_id) REFERENCES test_records(test_id)
);
CREATE INDEX IF NOT EXISTS idx_notes_test_id ON notes(test_id);

CREATE TABLE IF NOT EXISTS regression_info (
    test_id INTEGER NOT NULL,
    historical_test_id INTEGER NOT NULL,
    FOREIGN KEY (test_id) REFERENCES test_records(test_id)
);
