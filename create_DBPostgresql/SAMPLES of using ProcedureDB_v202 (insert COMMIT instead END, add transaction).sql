//--- 1. Просмотреть список активных запросов и найти нужный:
SELECT * FROM pg_stat_activity WHERE state = 'active';

//---- 2. Вежливо попросить запрос завершиться:
SELECT pg_cancel_backend(<pid of the process>)

//----3. Убить зависший запрос:
SELECT pg_terminate_backend(<pid of the process>)


select * from pg_stat_activity; //# посмотреть все запросы
select * from pg_stat_activity WHERE current_query like 'SELECT%'; //# посмотреть все SELECT запросы
select * from pg_stat_activity WHERE current_query like 'INSERT%';

//# снять все активные select запросы
SELECT pg_cancel_backend(procpid) as x FROM pg_stat_activity WHERE current_query like 'SELECT%';

//# снять запрос VACUUM
SELECT pg_cancel_backend(procpid) as x FROM  pg_stat_activity WHERE current_query like 'VACUUM%';

//--------------------------------------------------
//SELECT запросы можно снимать из ОС командой kill 
# ps auxww | grep ^postgres
...
postgres 15724 97.7 11.3 2332996 1871476 ?     Rs   07:50   1:53 postgres: postgres mybd 127.0.0.1(53624) SELECT
...
# kill 15724
----------------------------------------------------

 
-- v201    insert COMMIT instead END 

--##################################################################
--=================================================================#
-- --------------------------------------------------------------- #
--  вариант v201                                                   #
--  Изменения:                                                     #
--     1. Вставил      COMMIT вместо END                           #
-- --------------------------------------------------------------- #
--=================================================================#
--##################################################################




--=================================================================
--=                            mandrel (оправка)                  =
--=================================================================


------------------- Вставка объекта + оправки [1]------------------ 
-- insert objects and mandrels in one quary--
CREATE OR REPLACE PROCEDURE insert_objects_and_mandrel( 
                                                         IN    v_object_type_str  TEXT      --table objects, type: mandrel, pipe, billets
                                                       , IN    v_obj_number       TEXT      --table objects,
                                                       , IN    v_obj_generated_id TEXT      --table objects,
                                                       
                                                       , IN    v_mandrel_diameter FLOAT     --table mandrels,
                                                       , IN    v_condition        BOOL      --table mandrels,
                                                       , IN    v_last_detection   TIMESTAMP --table mandrels,
                                                       
                                                       , INOUT v_maxObjectID      INTEGER -- max(id) in table objects
                                                       , INOUT v_maxMandrelID     INTEGER -- max(id) in table mandrels 
                                         )
AS $$ 

-- first transaction
BEGIN

       
-- insert in table: object     
  
       INSERT INTO objects
                               ( 
                                  id
                                , obj_type
                                , obj_number
                                , obj_generated_id
                               )
                               VALUES
                               (
                                 DEFAULT
                               , (SELECT object_types.id FROM object_types WHERE object_types.name = v_object_type_str)
                               , v_obj_number
                               , v_obj_generated_id 
                               );
                               
                               
       -- find current max id in table objects 
       v_maxObjectID := (SELECT max(id) FROM objects );

 
-- second transaction is absent, we continue first transaction
-- insert in table: mandrels
 INSERT INTO mandrels
                               ( 
                                  id
                                , object_id
                                , diameter
                                , condition
                                , last_detection
                               )
                               VALUES
                               (
                                 DEFAULT
                               , v_maxObjectID
                               , v_mandrel_diameter
                               , v_condition
                               , v_last_detection 
                               );
                               
       -- find current max id in table mandrels 
       v_maxMandrelID := (SELECT max(id) FROM mandrels ) ;


COMMIT;
END;
$$ 
LANGUAGE plpgsql;


---- примеры запроса вставки в таблицы objects_and_mandrel ----
-- CALL insert_objects_and_mandrel( 'mandrel'::TEXT,  'number014'::TEXT, '26-08-2021'::TEXT, 508.8::FLOAT, TRUE::BOOL,  '26-08-2021 08:00:04.508'::TIMESTAMP,   0::INTEGER, 0::INTEGER);  


------------------------------------------------------------
--  insert in table mandrels_defects
------------------------------------------------------------


-- Procedure -------
-- insert in table mandrels --
CREATE OR REPLACE PROCEDURE insert_mandrel_defects( 
                                                       IN v_detected_timestamp TIMESTAMP  -- table mandrels_defects
                                                     , IN v_mandrel_id         INTEGER    -- table mandrels_defects
                                                     , IN v_defect_id          INTEGER    -- table mandrels_defects
                                                     , IN v_position           FLOAT      -- table mandrels_defects  
                                                     , IN v_size               FLOAT      -- table mandrels_defects
                                                     , IN v_depth              FLOAT      -- table mandrels_defects
                                                     , IN v_precision          FLOAT      -- table mandrels_defects
                                                     , IN v_image_url          TEXT       -- table mandrels_defects
                                                     
                                                   )

AS $$ 
BEGIN
       INSERT INTO mandrels_defects
                               ( 
                                  id
                                , detected_timestamp
                                , mandrel_id
                                , defect_id
                                , position
                                , size
                                , depth
                                , precision
                                , image_url
                               )
                               VALUES
                               (
                                 DEFAULT
                               , v_detected_timestamp
                               , v_mandrel_id
                               , v_defect_id
                               , v_position
                               , v_size
                               , v_depth
                               , v_precision
                               , v_image_url
                               );

COMMIT;
END;
$$
LANGUAGE plpgsql;



-- example:
CALL insert_mandrel_defects( '26-08-2021 08:00:05'::TIMESTAMP, 2::INTEGER, 501::FLOAT, 151::FLOAT, 9::FLOAT, -1::FLOAT, 'some path in system'::text, 107::INTEGER );
CALL insert_mandrel_defects( '26-08-2021 08:00:05', 2, 501, 151, 9, -1, 'some path in system', 107 );



--------------------------------------------------------------
-- insert in table images
--------------------------------------------------------------

CREATE OR REPLACE PROCEDURE insert_images(  IN v_object_id         INTEGER    -- table images, object id from table objects
                                           ,IN v_image_name        TEXT       -- table images, type: mandrel, pipe, billets
                                           ,IN v_image_size        INTEGER    -- table images, size in bytes
                                           ,IN v_image_heigth      INTEGER    -- table images, heigth in pixels
                                           ,IN v_image_width       INTEGER    -- table images, width in pixels
                                           ,IN v_image_channels    INTEGER    -- table images, for rgba = 4, for rgb = 3
                                           ,IN v_image_type        TEXT       -- table images, type of image : PNG, JPG or other
                                           ,IN v_image_description TEXT       -- table images, some discription
                                           ,IN v_image_data        BYTEA      -- table images, data
                                         )

AS $$ 
BEGIN
       INSERT INTO images
                               ( 
                                  id
                                , object_id
                                , image_name
                                , image_size
                                , image_heigth
                                , image_width
                                , image_channels
                                , image_type
                                , image_description
                                , image_data
                                
                               )
                               VALUES
                               (
                                 DEFAULT
                               , (SELECT max(id) FROM objects )
                               , v_image_name
                               , v_image_size
                               , v_image_heigth
                               , v_image_width
                               , v_image_channels
                               , (SELECT image_type.id FROM image_type WHERE image_type.type = v_image_type )
                               , v_image_description
                               , v_image_data
                               );

COMMIT;
END;
$$
LANGUAGE plpgsql;


--=================================================================
--=                    pipes                                      =
--=================================================================


------------------- Вставка объекта + трубы [1]-------------------- 
--        insert objects and pipes in one quary--
CREATE OR REPLACE PROCEDURE insert_objects_and_pipes( 
                                                         IN    v_object_type_str  TEXT        -- table objets, type: mandrel, pipe, billets
                                                       , IN    v_obj_generated_id TEXT        -- table objets
                                                       
                                                       , IN    v_pipe_diameter    FLOAT       -- table pipes
                                                       , IN    v_condition        BOOL        -- table pipes
                                                       , IN    v_last_detection   TIMESTAMP   -- table pipes
                                                       
                                                       , INOUT v_maxObjectID      INTEGER     -- max(id) in table objects
                                                       , INOUT v_maxPipeID        INTEGER     -- max(id) in table pipes 
                                                     )
AS $$ 

  -- first transaction
BEGIN

       
-- insert in table: object     
INSERT INTO objects
                               ( 
                                  id
                                , obj_type
                                , obj_number
                                , obj_generated_id
                               )
                               VALUES
                               (
                                 DEFAULT
                               , (SELECT object_types.id FROM object_types WHERE object_types.name = v_object_type_str)
                               , DEFAULT
                               , v_obj_generated_id 
                               );
                               
                               
       -- find current max id in table objects 
       v_maxObjectID := (SELECT max(id) FROM objects );
       
       


-- second transaction is absent, we continue first transaction


  
-- insert in table: pipes
 INSERT INTO pipes
                               ( 
                                  id
                                , object_id
                                , diameter
                                , condition
                                , last_detection
                               )
                               VALUES
                               (
                                 DEFAULT
                               , v_maxObjectID
                               , v_pipe_diameter
                               , v_condition
                               , v_last_detection 
                               );
                               
       -- find current max id in table pipes 
       v_maxPipeID := (SELECT max(id) FROM pipes ) ;


COMMIT;
END;
$$ 
LANGUAGE plpgsql;


--SAMPLE:





------------------------------------------------------------
--  insert in table pipes_defects
------------------------------------------------------------


-- Procedure -------
-- insert in table pipes_defects --
CREATE OR REPLACE PROCEDURE insert_pipe_defects( 
                                                      
                                                       IN v_pipe_id            INTEGER --table pipes_defects,
                                                     , IN v_defect_id          INTEGER --table pipes_defects,
                                                     , IN v_position           FLOAT   --table pipes_defects,     
                                                     , IN v_size               FLOAT   --table pipes_defects,
                                                     , IN v_depth              FLOAT   --table pipes_defects,
                                                     , IN v_precision          FLOAT   --table pipes_defects,
                                                     , IN v_image_url          TEXT    --table pipes_defects,
                                                     
                                                   )

AS $$ 
BEGIN
       INSERT INTO pipes_defects
                               ( 
                                  id
                                , pipe_id
                                , defect_id
                                , position
                                , size
                                , depth
                                , precision
                                , image_url
                               )
                               VALUES
                               (
                                 DEFAULT
                               , v_pipe_id
                               , v_defect_id
                               , v_position
                               , v_size
                               , v_depth
                               , v_precision
                               , v_image_url
                               );

COMMIT;
END;
$$
LANGUAGE plpgsql;




--=================================================================
--=                    billets                                    =
--=================================================================


------------------- Вставка объекта + гильзы [1]-------------------- 
--        insert objects and billet in one quary--
CREATE OR REPLACE PROCEDURE insert_objects_and_billets( 
                                                         IN    v_object_type_str  TEXT      -- table objects, type: mandrel, pipe, billets
                                                       , IN    v_obj_generated_id TEXT      -- table objects,  
                                                       
                                                       , IN    v_length           FLOAT     -- table billets
                                                       , IN    v_billet_diameter1 FLOAT     -- table billets
                                                       , IN    v_billet_diameter2 FLOAT     -- table billets
                                                       , IN    v_billet_diameter3 FLOAT     -- table billets
                                                       , IN    v_condition        BOOL      -- table billets
                                                       , IN    v_last_detection   TIMESTAMP -- table billets
                                                       
                                                       , INOUT v_maxObjectID      INTEGER   -- max(id) in table objects
                                                       , INOUT v_maxBilletID      INTEGER   -- max(id) in table billets 
                                                     )
AS $$
-- first transaction 
BEGIN

       
-- insert in table: object     
  
       INSERT INTO objects
                               ( 
                                  id
                                , obj_type
                                , obj_number
                                , obj_generated_id
                               )
                               VALUES
                               (
                                 DEFAULT
                               , (SELECT object_types.id FROM object_types WHERE object_types.name = v_object_type_str)
                               , DEFAULT
                               , v_obj_generated_id 
                               );
                               
                               
       -- find current max id in table objects 
       v_maxObjectID := (SELECT max(id) FROM objects );

-- second transaction is absent, we continue first transaction
  
-- insert in table: billets
 INSERT INTO billets
                               ( 
                                  id
                                , object_id
                                , length
                                , diameter1
                                , diameter2
                                , diameter3
                                , condition
                                , last_detection
                               )
                               VALUES
                               (
                                 DEFAULT
                               , v_maxObjectID
                               , v_length
                               , v_billet_diameter1
                               , v_billet_diameter2
                               , v_billet_diameter3
                               , v_condition
                               , v_last_detection 
                               );
                               
       -- find current max id in table billets 
       v_maxBilletID := (SELECT max(id) FROM billets ) ;


COMMIT; -- end first transaction
END;
$$ 
LANGUAGE plpgsql;



