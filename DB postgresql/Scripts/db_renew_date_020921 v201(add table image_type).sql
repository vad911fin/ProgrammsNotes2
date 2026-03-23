-- version v2.0.0  db with new table images 
-- TODO: think about CASCADE --

DROP table mandrels_defects_dictionary;
DROP table mandrels_defects;
DROP table mandrels;
DROP table pipes_defects_dictionary;
DROP table pipes_defects;
DROP table pipes;
DROP table billets;
DROP table object_types;
DROP table objects;

DROP view io.mandrels;
DROP view io.mandrels_defects_dictionary;
DROP view io.mandrels_with_defects;

-- COMMON --

create schema io;
create table io.todos (
  id serial primary key,
  done boolean not null default false,
  task text not null,
  due timestamptz
);
grant usage on schema io to tmk;
grant select on io.todos to tmk;

CREATE TABLE "object_types" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "name" TEXT NOT NULL  DEFAULT 'unspecified'
);

INSERT INTO object_types VALUES (DEFAULT, 'mandrel');
INSERT INTO object_types VALUES (DEFAULT, 'billet');
INSERT INTO object_types VALUES (DEFAULT, 'pipe');

CREATE TABLE "objects" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "obj_type" integer NOT NULL,
  "obj_number" TEXT NOT NULL DEFAULT '----',
  "obj_generated_id" TEXT NOT NULL DEFAULT 'test_object'
);

ALTER TABLE "objects" ADD FOREIGN KEY ("obj_type") REFERENCES "object_types" ("id");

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

-- Images --

CREATE TABLE "images" (
  "id"                SERIAL PRIMARY KEY NOT NULL,
  "object_id"         INTEGER NOT NULL,
  "image_name"        TEXT NOT NULL DEFAULT 'image00',
  "image_size"        INTEGER NOT NULL,
  "image_heigth"      INTEGER NOT NULL,
  "image_width"       INTEGER NOT NULL,
  "image_channels"    INTEGER NOT NULL,
  "image_type"        INTEGER NOT NULL,
  "image_description" TEXT NOT NULL DEFAULT '----',
  "image_data"        BYTEA NOT NULL  
);


-- Image_type --

CREATE TABLE "image_type" (
  "id"                SERIAL PRIMARY KEY NOT NULL,
  "type"              TEXT NOT NULL
);




-- MANDRELS --

CREATE TABLE "mandrels" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "object_id" integer NOT NULL,
  "diameter" FLOAT NOT NULL,
  "condition" BOOLEAN NOT NULL,
  "last_detection" timestamp NOT NULL
);

ALTER TABLE "mandrels" ADD FOREIGN KEY ("object_id") REFERENCES "objects" ("id");

CREATE TABLE "mandrels_defects_dictionary" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "name" TEXT NOT NULL,
  "payload" TEXT NOT NULL DEFAULT '{"description": "{"id":"not specified", "name":"not specified", "dimention":"mm"}"}',
  "template_url" TEXT NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/templates/mandrels'
);

CREATE VIEW io.mandrels_defects_dictionary AS
SELECT * FROM mandrels_defects_dictionary;

CREATE TABLE "mandrels_defects" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "detected_timestamp" timestamp NOT NULL,
  "mandrel_id" integer NOT NULL,
  "defect_id" integer NOT NULL DEFAULT 0,
  "position" FLOAT NOT NULL DEFAULT -1,
  "size" FLOAT NOT NULL DEFAULT 0,
  "depth" FLOAT NOT NULL DEFAULT 0,
  "precision" float NOT NULL DEFAULT -1,
  "image_url" TEXT NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/long_term'
);

ALTER TABLE "mandrels_defects" ADD FOREIGN KEY ("mandrel_id") REFERENCES "mandrels" ("id");
ALTER TABLE "mandrels_defects" ADD FOREIGN KEY ("defect_id") REFERENCES "mandrels_defects_dictionary" ("id");

CREATE OR REPLACE VIEW io.mandrels AS
select objects.obj_generated_id as object_id, object_types.name as type, objects.obj_number as number, mandrels.diameter, mandrels.condition as condition, mandrels.last_detection as last_detection, mandrels_defects_dictionary.name as defect_name, mandrels_defects.depth as defect_depth, mandrels_defects.size as defect_size, mandrels_defects.image_url as defect_views, mandrels_defects_dictionary.template_url as defect_template from mandrels inner join objects on mandrels.object_id = objects.id inner join object_types on object_types.id = objects.obj_type inner join mandrels_defects on mandrels_defects.mandrel_id = mandrels.id inner join mandrels_defects_dictionary on mandrels_defects.defect_id = mandrels_defects_dictionary.id;

CREATE OR REPLACE VIEW io.mandrels_with_defects AS
select objects.obj_generated_id as object_id, object_types.name as type, objects.obj_number as number, mandrels.diameter, mandrels.condition as condition, mandrels.last_detection as last_detection, mandrels_defects_dictionary.name as defect_name, mandrels_defects.position as defect_position, mandrels_defects.depth as defect_depth, mandrels_defects.size as defect_size, mandrels_defects.dimention as dimention, mandrels_defects.image_url as defect_preview, mandrels_defects_dictionary.template_url as defect_template from mandrels inner join objects on mandrels.object_id = objects.id inner join object_types on object_types.id = objects.obj_type inner join mandrels_defects on mandrels_defects.mandrel_id = mandrels.id inner join mandrels_defects_dictionary on mandrels_defects.defect_id = mandrels_defects_dictionary.id;

-- PIPES --

CREATE TABLE "pipes" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "object_id" integer NOT NULL,
  "diameter" FLOAT NOT NULL,
  "condition" BOOLEAN NOT NULL,
  "last_detection" timestamp NOT NULL
);

ALTER TABLE "pipes" ADD FOREIGN KEY ("object_id") REFERENCES "objects" ("id");

CREATE TABLE "pipes_defects_dictionary" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "name" TEXT NOT NULL,
  "payload" TEXT NOT NULL DEFAULT '{"description": "{"id":"not specified", "name":"not specified", "dimention":"mm"}"}',
  "template_url" TEXT NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/templates/pipes'
);

CREATE OR REPLACE VIEW io.pipes_defects_dictionary AS
SELECT * FROM pipes_defects_dictionary;

CREATE TABLE "pipes_defects" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "pipe_id" integer NOT NULL,
  "defect_id" integer NOT NULL DEFAULT 0,
  "position" FLOAT NOT NULL DEFAULT -1,
  "size" FLOAT NOT NULL DEFAULT 0,
  "depth" FLOAT NOT NULL DEFAULT 0,
  "precision" float NOT NULL DEFAULT -1,
  "image_url" TEXT NOT NULL DEFAULT 'http://79.173.96.138:5080/media/fsdb/long_term/'
);

ALTER TABLE "pipes_defects" ADD FOREIGN KEY ("pipe_id") REFERENCES "pipes" ("id");
ALTER TABLE "pipes_defects" ADD FOREIGN KEY ("defect_id") REFERENCES "pipes_defects_dictionary" ("id");

CREATE OR REPLACE VIEW io.pipes AS
select objects.obj_generated_id as object_id, object_types.name as type, objects.obj_number as number, pipes.diameter, pipes.condition as condition, pipes.last_detection as last_detection, pipes_defects_dictionary.name as defect_name, pipes_defects.depth as defect_depth, pipes_defects.size as defect_size, pipes_defects.image_url as defect_views, pipes_defects_dictionary.template_url as defect_template from pipes inner join objects on pipes.object_id = objects.id inner join object_types on object_types.id = objects.obj_type inner join pipes_defects on pipes_defects.pipe_id = pipes.id inner join pipes_defects_dictionary on pipes_defects.defect_id = pipes_defects_dictionary.id;

CREATE OR REPLACE VIEW io.pipes_with_defects AS
select objects.obj_generated_id as object_id, object_types.name as type, objects.obj_number as number, pipes.diameter, pipes.condition as condition, pipes.last_detection as last_detection, pipes_defects_dictionary.name as defect_name, pipes_defects.position as defect_position, pipes_defects.depth as defect_depth, pipes_defects.size as defect_size, pipes_defects.image_url as defect_preview, pipes_defects_dictionary.template_url as defect_template from pipes inner join objects on pipes.object_id = objects.id inner join object_types on object_types.id = objects.obj_type inner join pipes_defects on pipes_defects.pipe_id = pipes.id inner join pipes_defects_dictionary on pipes_defects.defect_id = pipes_defects_dictionary.id;

-- BILLETS --

CREATE TABLE "billets" (
  "id" SERIAL PRIMARY KEY NOT NULL,
  "object_id" integer NOT NULL,
  "length" FLOAT NOT NULL,
  "diameter1" FLOAT NOT NULL,
  "diameter2" FLOAT NOT NULL,
  "diameter3" FLOAT NOT NULL,
  "condition" BOOLEAN NOT NULL,
  "last_detection" timestamp NOT NULL
);

ALTER TABLE "billets" ADD FOREIGN KEY ("object_id") REFERENCES "objects" ("id");

CREATE OR REPLACE VIEW io.billets AS
select objects.obj_generated_id as object_id, object_types.name as type, objects.obj_number as number, billets.length, billets.diameter1, billets.diameter2, billets.diameter3, billets.condition as condition, billets.last_detection as last_detection from billets inner join objects on billets.object_id = objects.id inner join object_types on object_types.id = objects.obj_type;



