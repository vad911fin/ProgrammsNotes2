-- version v3.0.0  

-- ROLES
SET default_transaction_read_only = off;

SET client_encoding = 'UTF8';
SET standard_conforming_strings = on;

DO
$do$
BEGIN
IF NOT EXISTS(SELECT * FROM pg_catalog.pg_roles WHERE rolname = 'tmk') THEN
BEGIN
	CREATE ROLE tmk;
	ALTER ROLE tmk WITH NOSUPERUSER INHERIT NOCREATEROLE NOCREATEDB LOGIN NOREPLICATION NOBYPASSRLS PASSWORD 'SCRAM-SHA-256$4096:6t+iVn2RmonxrgkAF5AB1Q==$CX9FDBY8YLM/f1xgTY4dCCRZV2uFa+gMMGaA+QSr/eo=:poAgwRzJvF66q/RFrdzDCIw252wd0yF/POHV82g3+AE=';
	END;
END IF;
IF NOT EXISTS(SELECT * FROM pg_catalog.pg_roles WHERE rolname = 'api_anon') THEN
BEGIN
	CREATE ROLE api_anon;
	ALTER ROLE api_anon WITH NOSUPERUSER INHERIT NOCREATEROLE NOCREATEDB NOLOGIN NOREPLICATION NOBYPASSRLS;
	END;
END IF;
IF NOT EXISTS(SELECT * FROM pg_catalog.pg_roles WHERE rolname = 'api_auth') THEN
BEGIN
	CREATE ROLE api_auth;
	ALTER ROLE api_auth WITH NOSUPERUSER NOINHERIT NOCREATEROLE NOCREATEDB LOGIN NOREPLICATION NOBYPASSRLS PASSWORD 'SCRAM-SHA-256$4096:jjHtWqHAcRKJ88viMD4JZw==$NkKWgNId51dpA6rvE+XdesTI3JkbyNPrEEUO0tGzSFI=:vfZIbEDIuae2jZReXp+YLk0E6LcxTJgWhbmFKzmOVC0=';
	END;
END IF;
IF NOT EXISTS(SELECT * FROM pg_catalog.pg_roles WHERE rolname = 'vadim') THEN
BEGIN
	CREATE ROLE vadim;
    ALTER ROLE vadim WITH NOSUPERUSER INHERIT NOCREATEROLE NOCREATEDB LOGIN NOREPLICATION NOBYPASSRLS PASSWORD 'SCRAM-SHA-256$4096:rYv2byQ5rPY/V6xGrh8DKA==$mxRt2JMuAxOf/p22zGgV+vzgJdPil69iuqfuVNRcaGI=:Cr4gOAkXXNcmBKaj866rl1QJgJEQqtq33DpKtRR+3j8=';
	END;
END IF;
IF NOT EXISTS(SELECT * FROM pg_catalog.pg_roles WHERE rolname = 'postgres') THEN
BEGIN
	CREATE ROLE postgres;
    ALTER ROLE postgres WITH SUPERUSER INHERIT CREATEROLE CREATEDB LOGIN REPLICATION BYPASSRLS PASSWORD 'SCRAM-SHA-256$4096:mxH58nabPozeBSI5SJteVQ==$pVdy+MetqfZtqLwmoJ9ODPdnOBhtThsQu3Mjcah8qaA=:Uese4u4OSKmxOzEF7mFQ8rbrskC96V8Fk3GVTxx/MfY=';
	END;
END IF;
END;
$do$;

GRANT api_anon TO api_auth GRANTED BY postgres;
-- ROLES

-- PART ONLY FOR WEB PRESENTATION
create schema io;

grant usage on schema io to tmk;
-- PART ONLY FOR WEB PRESENTATION

-- CREATE COMMON TABLES
CREATE TABLE "version" (
  "id"   SERIAL PRIMARY KEY NOT NULL,
  "version" TEXT NOT NULL  DEFAULT '3.0.0'
);
INSERT INTO version VALUES (DEFAULT, DEFAULT);

CREATE TABLE "object_types" (
  "id"   SERIAL PRIMARY KEY NOT NULL,
  "name" TEXT               NOT NULL  DEFAULT 'unspecified'
);

--INSERT DATA IN TABLE object_types
INSERT INTO object_types VALUES (DEFAULT, 'mandrel');
INSERT INTO object_types VALUES (DEFAULT, 'billet' );
INSERT INTO object_types VALUES (DEFAULT, 'pipe'   );

CREATE TABLE "objects" (
  "id"               SERIAL PRIMARY KEY NOT NULL,
  "obj_type"         integer NOT NULL,
  "obj_number"       TEXT    NOT NULL DEFAULT '----',
  "obj_generated_id" TEXT    NOT NULL DEFAULT 'test_object',
	CONSTRAINT obj_types_fk
	FOREIGN KEY ("obj_type") REFERENCES "object_types" ("id") ON DELETE CASCADE
);
-- CREATE COMMON TABLES

-- NOTIFICATION FOR WINNUM SERVICE (COMMON) --
CREATE OR REPLACE FUNCTION new_object_created() RETURNS TRIGGER AS $$
DECLARE retstr varchar(254);
BEGIN                       
    IF TG_OP = 'INSERT' THEN
    retstr := NEW.obj_generated_id;
EXECUTE format('NOTIFY new_object_event, %L', quote_nullable(retstr));
        RETURN NEW;
    END IF;
END;                
$$ LANGUAGE plpgsql;

CREATE TRIGGER new_obj AFTER INSERT ON objects FOR EACH ROW EXECUTE PROCEDURE new_object_created();
-- TODO: procedure and trigger on update (update_obj/obj_number_detected())

-- CREATE BASE

-- BILLETS --
CREATE TABLE "billets" (
  "id"             SERIAL PRIMARY KEY NOT NULL,
  "object_id"      integer   NOT NULL,
  "length"         FLOAT     NOT NULL,
  "diameter1"      FLOAT     NOT NULL,
  "diameter2"      FLOAT     NOT NULL,
  "diameter3"      FLOAT     NOT NULL,
  "condition"      BOOLEAN   NOT NULL,
  "last_detection" timestamp NOT NULL,
	CONSTRAINT obj_id_billets_fk
	FOREIGN KEY ("object_id") REFERENCES "objects" ("id") ON DELETE CASCADE	
);

CREATE TABLE "billets_diameters" (
  "id"             SERIAL PRIMARY KEY NOT NULL,
  "billets_id"     integer   NOT NULL,
  "length_from_begin"   FLOAT     NOT NULL,
  "diameter_value"      FLOAT     NOT NULL,
	CONSTRAINT id_billets_fk
	FOREIGN KEY ("billets_id") REFERENCES "billets" ("id") ON DELETE CASCADE	
);

CREATE OR REPLACE VIEW io.billets AS
select objects.obj_generated_id as object_id, object_types.name as type, objects.obj_number as number, billets.length, billets.diameter1, billets.diameter2, billets.diameter3, billets.condition as condition, billets.last_detection as last_detection from billets inner join objects on billets.object_id = objects.id inner join object_types on object_types.id = objects.obj_type;

CREATE OR REPLACE VIEW io.billets_diameters AS
select billets_diameters.length_from_begin as length, billets_diameters.diameter_value as diameter from billets, billets_diameters where billets_diameters.billets_id = billets.id;

-- MANDRELS --
CREATE TABLE "mandrels" (
  "id"             SERIAL PRIMARY KEY NOT NULL,
  "object_id"      integer   NOT NULL,
  "diameter"       FLOAT     NOT NULL,
  --"condition"      BOOLEAN   NOT NULL, --remove
  "has_defects"      BOOLEAN   NOT NULL,	--new	
  "has_critical_defects"      BOOLEAN   NOT NULL,	--new --calculated
  "last_detection" timestamp NOT NULL,
	CONSTRAINT id_mandrels_fk
	FOREIGN KEY ("object_id") REFERENCES "objects" ("id") ON DELETE CASCADE		
);

CREATE TABLE "mandrels_defects_dictionary" (
  "id"           SERIAL PRIMARY KEY NOT NULL,
  "name"         TEXT NOT NULL,
  "payload"      TEXT NOT NULL DEFAULT '{"description": "{"id":"not specified", "name":"not specified", "dimention":"mm"}"}',
  "template_url" TEXT NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/templates/mandrels',
  "critical_length"             FLOAT     NOT NULL DEFAULT  100, -- new
  "critical_width"              FLOAT     NOT NULL DEFAULT  10, -- new
  "critical_depth"              FLOAT     NOT NULL DEFAULT  1 -- new	
);

--INSERT DATA IN TABLE mandrels_defects_dictionary
INSERT INTO mandrels_defects_dictionary VALUES (DEFAULT, 'cometa', DEFAULT, DEFAULT,DEFAULT,DEFAULT,DEFAULT);
INSERT INTO mandrels_defects_dictionary VALUES (DEFAULT, 'non specified', DEFAULT, DEFAULT,DEFAULT,DEFAULT,DEFAULT);

CREATE VIEW io.mandrels_defects_dictionary AS
SELECT * FROM mandrels_defects_dictionary;

CREATE TABLE "mandrels_defects" (
  "id"                 SERIAL PRIMARY KEY NOT NULL,
  "detected_timestamp" timestamp NOT NULL,
  "mandrel_id"         integer   NOT NULL,
  "defect_id"          integer   NOT NULL DEFAULT  0,
  "position"           FLOAT     NOT NULL DEFAULT -1,
  --"size"               FLOAT     NOT NULL DEFAULT  0, --remove
  "length"             FLOAT     NOT NULL DEFAULT  0, -- new
  "width"              FLOAT     NOT NULL DEFAULT  0, -- new
  "depth"              FLOAT     NOT NULL DEFAULT  0,
  "precision"          float     NOT NULL DEFAULT -1, --not used
  "square"             float     NOT NULL DEFAULT  0,	--new
  "is_critical"        BOOLEAN   NOT NULL, --new -- calculated
  "image_url"          TEXT      NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/long_term',
	CONSTRAINT id_mandrels_defects_fk1
	FOREIGN KEY ("mandrel_id") REFERENCES "mandrels" ("id") ON DELETE CASCADE,
	CONSTRAINT id_mandrels_defects_fk2
	FOREIGN KEY ("defect_id") REFERENCES "mandrels_defects_dictionary" ("id") ON DELETE CASCADE	
);

CREATE OR REPLACE VIEW io.mandrels AS
select objects.obj_generated_id as object_id, 
       object_types.name as type, 
	   objects.obj_number as number, 
	   mandrels.diameter, 
	   (select count(*) as number_of_defects from mandrels_defects, mandrels where mandrels_defects.mandrel_id = mandrels.id),
	   mandrels.has_defects as has_defects, 	   
	   mandrels.has_critical_defects as has_critical_defects, 
	   mandrels.last_detection as last_detection 
from mandrels inner join objects on mandrels.object_id = objects.id 
              inner join object_types on object_types.id = objects.obj_type 
			  inner join mandrels_defects on mandrels_defects.mandrel_id = mandrels.id 
			  inner join mandrels_defects_dictionary on mandrels_defects.defect_id = mandrels_defects_dictionary.id;

CREATE OR REPLACE VIEW io.mandrels_with_defects AS
select objects.obj_generated_id as object_id, 
       object_types.name as type, 
	   objects.obj_number as number, 
	   mandrels.diameter, 
	   mandrels.has_critical_defects as has_critical_defects, 
	   mandrels.last_detection as last_detection, 
	   mandrels_defects_dictionary.name as defect_name, 
	   mandrels_defects.position as defect_position, 
	   mandrels_defects.depth as defect_depth, 
	   mandrels_defects.length as defect_lenght, 
	   mandrels_defects.width as defect_width, 
	   mandrels_defects.square as defect_square,
	   mandrels_defects.is_critical as is_critical, 
	   mandrels_defects.image_url as defect_preview, 
	   mandrels_defects_dictionary.template_url as defect_template 
from mandrels inner join objects on mandrels.object_id = objects.id 
              inner join object_types on object_types.id = objects.obj_type 
			  inner join mandrels_defects on mandrels_defects.mandrel_id = mandrels.id 
			  inner join mandrels_defects_dictionary on mandrels_defects.defect_id = mandrels_defects_dictionary.id;

-- PIPES --

CREATE TABLE "pipes" (
  "id"             		SERIAL PRIMARY KEY NOT NULL,
  "object_id"     		integer   NOT NULL,
  "diameter"       		FLOAT     NOT NULL,
  --"condition"      	BOOLEAN   NOT NULL, --remove
  "has_defects"     	BOOLEAN   NOT NULL, --new 
  "has_critial_defects" BOOLEAN   NOT NULL, --new -- calculated	
  "last_detection" 		timestamp NOT NULL,
	CONSTRAINT id_pipes_fk
	FOREIGN KEY ("object_id") REFERENCES "objects" ("id") ON DELETE CASCADE	
);

CREATE TABLE "pipes_defects_dictionary" (
  "id"           SERIAL PRIMARY KEY NOT NULL,
  "name"         TEXT NOT NULL,
  "payload"      TEXT NOT NULL DEFAULT '{"description": "{"id":"not specified", "name":"not specified", "dimention":"mm"}"}',
  "template_url" TEXT NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/templates/pipes',
  "critical_length"             FLOAT     NOT NULL DEFAULT  100, -- new
  "critical_width"              FLOAT     NOT NULL DEFAULT  10, -- new
  "critical_depth"              FLOAT     NOT NULL DEFAULT  1 -- new		
);

--INSERT DATA IN TABLE pipes_defects_dictionary
INSERT INTO pipes_defects_dictionary VALUES (DEFAULT, 'shell', DEFAULT, DEFAULT,DEFAULT,DEFAULT,DEFAULT);
INSERT INTO pipes_defects_dictionary VALUES (DEFAULT, 'birdhouse', DEFAULT, DEFAULT,DEFAULT,DEFAULT,DEFAULT);
INSERT INTO pipes_defects_dictionary VALUES (DEFAULT, 'imprint', DEFAULT, DEFAULT,DEFAULT,DEFAULT,DEFAULT);
INSERT INTO pipes_defects_dictionary VALUES (DEFAULT, 'non specified', DEFAULT, DEFAULT,DEFAULT,DEFAULT,DEFAULT);

CREATE OR REPLACE VIEW io.pipes_defects_dictionary AS
SELECT * FROM pipes_defects_dictionary;

CREATE TABLE "pipes_defects" (
  "id"        SERIAL PRIMARY KEY NOT NULL,
  "pipe_id"   integer NOT NULL,
  "defect_id" integer NOT NULL DEFAULT  0,
  "position"  FLOAT   NOT NULL DEFAULT -1,
  --"size"      FLOAT   NOT NULL DEFAULT  0, --remove
  "length"             FLOAT     NOT NULL DEFAULT  0, -- new
  "width"              FLOAT     NOT NULL DEFAULT  0, -- new
  "depth"              FLOAT     NOT NULL DEFAULT  0,
  "precision"          float     NOT NULL DEFAULT -1, -- not used
  "square"             float     NOT NULL DEFAULT  0,	--new
  "is_critical"        BOOLEAN   NOT NULL, --new -- calculated
  "image_url" TEXT    NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/long_term/',
		CONSTRAINT id_pipes_defects_fk1
	FOREIGN KEY ("pipe_id") REFERENCES "pipes" ("id") ON DELETE CASCADE,
		CONSTRAINT id_pipes_defects_fk2
	FOREIGN KEY ("defect_id") REFERENCES "pipes_defects_dictionary" ("id") ON DELETE CASCADE	
);

--select count(*) as numer_of_defects from pipes_defects,pipes where pipes_defects.pipe_id = pipes.id;
--select count(*) as numer_of_critical_defects from pipes_defects,pipes where pipes_defects.pipe_id = pipes.id and pipes_defects.is_critical = TRUE;
--select ((select count(*) as numer_of_critical_defects from pipes_defects,pipes where pipes_defects.pipe_id = pipes.id and pipes_defects.is_critical = TRUE)=0) as has_critical_defects from pipes_defects,pipes where pipes_defects.pipe_id = pipes.id AND (select count(*) as numer_of_defects from pipes_defects,pipes where pipes_defects.pipe_id = pipes.id and pipes_defects.is_critical = TRUE)>0;

-- changed VIEW --
CREATE OR REPLACE VIEW io.pipes AS
select objects.obj_generated_id as object_id, 
	   object_types.name as type, 
	   objects.obj_number as number, 
	   (select count(*) as number_of_defects from pipes_defects, pipes where pipes_defects.pipe_id = pipes.id),
	   pipes.diameter as diameter, 
	   pipes.has_defects as has_defects, 
	   pipes.last_detection as last_detection, 
	   pipes.has_critial_defects as has_critial_defects 
from pipes inner join objects on pipes.object_id = objects.id 
           inner join object_types on object_types.id = objects.obj_type 
		   inner join pipes_defects on pipes_defects.pipe_id = pipes.id 
		   inner join pipes_defects_dictionary on pipes_defects.defect_id = pipes_defects_dictionary.id;

-- changed VIEW --
CREATE OR REPLACE VIEW io.pipes_with_defects AS
select objects.obj_generated_id as object_id, 
       object_types.name as type, 
	   objects.obj_number as number, 
	   pipes.last_detection as last_detection, 
	   pipes_defects_dictionary.name as defect_name, 
	   pipes_defects.position as defect_position, 
	   pipes_defects.depth as defect_depth, 
	   pipes_defects.length as defect_length, 
	   pipes_defects.width as defect_width, 
	   pipes_defects.square as defect_sqruare, 
	   pipes_defects.is_critical as is_critical, 
	   pipes_defects.image_url as defect_preview, 
	   pipes_defects_dictionary.template_url as defect_template 
from pipes inner join objects on pipes.object_id = objects.id 
           inner join object_types on object_types.id = objects.obj_type 
		   inner join pipes_defects on pipes_defects.pipe_id = pipes.id 
		   inner join pipes_defects_dictionary on pipes_defects.defect_id = pipes_defects_dictionary.id;


-- CREATE BASE