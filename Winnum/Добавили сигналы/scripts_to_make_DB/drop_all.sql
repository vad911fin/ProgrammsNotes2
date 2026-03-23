-- version v3.0.0  
-- DROP all tables, views, objects  and schemas --

DROP table  IF EXISTS mandrels_defects_dictionary CASCADE;
DROP table  IF EXISTS mandrels_defects CASCADE;
DROP table  IF EXISTS mandrels CASCADE;

DROP table  IF EXISTS pipes_defects_dictionary CASCADE;
DROP table  IF EXISTS pipes_defects CASCADE;
DROP table  IF EXISTS pipes CASCADE;

DROP table IF EXISTS billets_diameters CASCADE;
DROP table IF EXISTS billets CASCADE;

DROP FUNCTION IF EXISTS new_object_created() CASCADE;

DROP table IF EXISTS objects CASCADE;
DROP table IF EXISTS object_types CASCADE;

DROP table IF EXISTS version CASCADE;

DROP SCHEMA IF EXISTS io;
