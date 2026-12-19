BEGIN TRANSACTION;

INSERT INTO users (username, password_hash) VALUES ('fakeuser', 'hash_factice_123');
INSERT INTO projects (name, id_owner) VALUES ('MonSuperProjet', 1);
INSERT INTO access (id_user, id_project, canWrite) VALUES (1, 1, true);


COMMIT;