BEGIN TRANSACTION;
CREATE TABLE IF NOT EXISTS "access" (
	"id_user"	INTEGER NOT NULL,
	"id_project"	INTEGER NOT NULL,
	"canWrite"	BOOL NOT NULL DEFAULT 0,
	PRIMARY KEY("id_user","id_project"),
	FOREIGN KEY("id_project") REFERENCES "projects"("id") ON DELETE CASCADE,
	FOREIGN KEY("id_user") REFERENCES "users"("id") ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS "projectTag" (
	"projectId"	INTEGER,
	"tagId"	INTEGER,
	PRIMARY KEY("projectId","tagId"),
	FOREIGN KEY("projectId") REFERENCES "projects"("id") ON DELETE CASCADE,
	FOREIGN KEY("tagId") REFERENCES "tag"("id") ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS "projects" (
	"id"	INTEGER,
	"name"	VARCHAR(100) NOT NULL,
	"id_owner"	INTEGER,
	"main_file"	VARCHAR(255) NOT NULL,
	PRIMARY KEY("id" AUTOINCREMENT),
	UNIQUE("name","id_owner"),
	FOREIGN KEY("id_owner") REFERENCES "users"("id") ON DELETE SET NULL
);
CREATE TABLE IF NOT EXISTS "tag" (
	"id"	INTEGER,
	"name"	VARCHAR(255) NOT NULL,
	"id_owner"	INTEGER,
	PRIMARY KEY("id" AUTOINCREMENT),
	UNIQUE("name","id_owner"),
	FOREIGN KEY("id_owner") REFERENCES "users"("id") ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS "users" (
	"id"	INTEGER,
	"username"	VARCHAR(50) NOT NULL UNIQUE,
	"password_hash"	VARCHAR(255),
	"eldap_id"	VARCHAR(255),
	PRIMARY KEY("id" AUTOINCREMENT)
);
COMMIT;
