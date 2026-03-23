-- It's a draw with functions for readers -- dont use 

-- Procedure for readerDB


-- readerDB_billet_byObjectID
CREATE OR REPLACE PROCEDURE public.load_record07(v_object_id integer, INOUT v_id integer, INOUT v_name text, INOUT v_age integer, INOUT v_salary double precision, INOUT v_detected timestamp with time zone)
 LANGUAGE plpgsql
AS $procedure$ 
DECLARE

r names%rowtype;
var_tablename  ALIAS FOR $1;
var_num_record ALIAS FOR $2;
var_id         ALIAS FOR $3;
var_name       ALIAS FOR $4;
var_age        ALIAS FOR $5;
var_salary     ALIAS FOR $6;
var_detected   ALIAS FOR $7;

BEGIN

  FOR r IN
                SELECT   *
                FROM     $1
                WHERE    id = var_num_record
  LOOP
    var_id   = r.id;
    var_name = r.name;
    var_age  = r.age;
    var_salary  = r.salary;
    var_detected  = r.detected;
    
  END LOOP;
 

END;               
$procedure$
;



call load_record07('names', 12, 0, 'next_name', 0, 120.0, '2021-10-12 09:58:49.131 +0300');



//---------------------------------------------- Mandrels [1]---------------------------------------------

-- create own type t_mandrels
CREATE TYPE t_madrels AS (
      object_id              INTEGER -- tab objects
    , obj_type               INTEGER -- tab objects
    , obj_number             TEXT    -- tab objects
    , obj_generated_id       TEXT    -- tab objects
    , mandrel_id             INTEGER     -- tab mandrels
    , mandrel_diameter       FLOAT       -- tab mandrels
    , mandrel_condition      BOOL        -- tab mandrels
    , mandrel_last_detection TIMESTAMP   -- tab mandrels   -- USE TIMESTAMPTZ !!! in everywhere
    , defect_id              INTEGER  -- tab mandrels_defects
    , defect_position        FLOAT    -- tab mandrels_defects
    , defect_size            FLOAT    -- tab mandrels_defects
    , defect_depth           FLOAT    -- tab mandrels_defects
    , defect_precision       FLOAT    -- tab mandrels_defects
    , defect_image_url       TEXT     -- tab mandrels_defects
);



CREATE OR REPLACE FUNCTION loadRecord_mandrel_byObjectID( IN v_object_id INTEGER)
RETURNS SETOF t_madrels AS $$
BEGIN
  RETURN QUERY SELECT 
             -- set names for columns
              obj.id               AS object_id          -- tab objects
          ,   obj.obj_type         AS obj_type           -- tab objects
          ,   obj.obj_number       AS obj_number         -- tab objects
          ,   obj.obj_generated_id AS obj_generated_id   -- tab objects
          ,   m.id                 AS mandrel_id             -- tab mandrels
          ,   m.diameter           AS mandrel_diameter       -- tab mandrels
          ,   m.condition          AS mandrel_condition      -- tab mandrels
          ,   m.last_detection     AS mandrel_last_detection -- tab mandrels
          , m_d.defect_id          AS defect_id              -- tab mandrels_defects
          , m_d.position           AS defect_position        -- tab mandrels_defects
          , m_d.size               AS defect_size            -- tab mandrels_defects
          , m_d.depth              AS defect_depth           -- tab mandrels_defects
          , m_d.precision          AS defect_precision       -- tab mandrels_defects
          , m_d.image_url          AS defect_image_url       -- tab mandrels_defects
          
      FROM objects AS obj
INNER JOIN mandrels as m           ON obj.id = m.object_id
INNER JOIN mandrels_defects as m_d ON m.id = m_d.mandrel_id
WHERE m.id = v_object_id ;  -- задавай здесь условие, сработает, проверено
END
$$ LANGUAGE plpgsql;



sample: select loadRecord_mandrel_byObjectID(25);
//---------------------------------------------- Mandrels [1]---------------------------------------------