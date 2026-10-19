DROP TABLE IF EXISTS access;
DROP TABLE IF EXISTS projects;
DROP TABLE IF EXISTS users;



CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username VARCHAR(50) NOT NULL,
    password_hash VARCHAR(255) NOT NULL
);

CREATE TABLE IF NOT EXISTS projects (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(100) NOT NULL,
    id_owner INTEGER,

    CONSTRAINT fk_owner
    FOREIGN KEY (id_owner) REFERENCES users(id)
    ON DELETE SET NULL
);

CREATE TABLE IF NOT EXISTS access (
    id_user INTEGER NOT NULL,
    id_project INTEGER NOT NULL,
    rights VARCHAR(15) NOT NULL CHECK (rights IN ('read', 'write')),

    PRIMARY KEY (id_user, id_project),

    CONSTRAINT fk_user
    FOREIGN KEY (id_user) REFERENCES users(id)
    ON DELETE CASCADE,

    CONSTRAINT fk_project
    FOREIGN KEY (id_project) REFERENCES projects(id)
    ON DELETE CASCADE
);