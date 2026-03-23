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
//--------------------------------------------------

 
 
 
//------------------- Вставка объекта [1]-------------------- 
-- insert objects --
CREATE OR REPLACE FUNCTION insert_objects( 
                                             v_object_type_str  TEXT     -- type: mandrel, pipe, billets
                                           , v_obj_number       TEXT
                                           , v_obj_generated_id TEXT 
                                         )
RETURNS VOID AS
$$ 
BEGIN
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

END;
$$
LANGUAGE plpgsql;


// ---- примеры запроса вставки в  ----
SELECT insert_objects( 'mandrel',  'number014', '26-08-2021');  
SELECT insert_objects( 'pipe',  'number014', '26-08-2021');  
SELECT insert_objects( 'billet',  'number015', '26-08-2021 14:18:00'); 


-- Procedure -------
-- insert objects --
CREATE OR REPLACE PROCEDURE insert_objects( 
                                            IN v_object_type_str  TEXT     -- type: mandrel, pipe, billets
                                           ,IN v_obj_number       TEXT
                                           ,IN v_obj_generated_id TEXT 
                                         )

AS $$ 
BEGIN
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

END;
$$
LANGUAGE plpgsql;






CALL insert_objects( 'mandrel',  'number015', '26-08-2021 48:15:00');  
CALL insert_objects( 'pipe',  'number014', '26-08-2021');  
CALL insert_objects( 'billet',  'number015', '26-08-2021 14:18:00'); 





//------------------- Вставка объекта [2]--------------------                                               




// ------------------------------------------------------------
//  insert in table mandrels 
// ------------------------------------------------------------



-- Procedure -------
-- insert in table mandrels --
CREATE OR REPLACE PROCEDURE insert_mandrel( 
                                              IN v_mandrel_diameter  FLOAT
                                            , IN v_condition         BOOL
                                            , IN v_last_detection    TIMESTAMP
                                            )

AS $$ 
BEGIN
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
                               , (SELECT max(id) FROM objects )
                               , v_mandrel_diameter
                               , v_condition
                               , v_last_detection 
                               );

END;
$$
LANGUAGE plpgsql;


// samples 
CALL insert_mandrel(500, true, '26-08-2021 08:00:05');


//----------------------------------------------------------------------------------

 ------------------------------------------------------------
 --  insert in table mandrels_defects
 ------------------------------------------------------------


-- Procedure -------
-- insert in table mandrels --
CREATE OR REPLACE PROCEDURE insert_mandrel_defects( 
                                                       v_detected_timestamp TIMESTAMP
                                                     , v_defect_id          INTEGER
                                                     , v_position           FLOAT        
                                                     , v_size               FLOAT
                                                     , v_depth              FLOAT
                                                     , v_precision          FLOAT
                                                     , v_image_url          TEXT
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
                               , (select  max(id) as max_mandrel_id from mandrels m)
                               , v_defect_id
                               , v_position
                               , v_size
                               , v_depth
                               , v_precision
                               , v_image_url
                               );

END;
$$
LANGUAGE plpgsql;



-- sample:
CALL insert_mandrel_defects( '26-08-2021 08:00:05', 2, 501, 151, 9, -1, 'some path in system' );

--------------------------------------------------------------------


--------------------------------------------------------------
-- insert in table images  не закончил
--------------------------------------------------------------

CREATE OR REPLACE PROCEDURE insert_images( 
                                            IN v_image_name        TEXT       -- type: mandrel, pipe, billets
                                           ,IN v_image_size        INTEGER    -- size in bytes
                                           ,IN v_image_heigth      INTEGER    -- heigth in pixels
                                           ,IN v_image_width       INTEGER    -- width in pixels
                                           ,IN v_image_channels    INTEGER    -- for rgba = 4
                                           ,IN v_image_type        TEXT       -- type of image : PNG, JPG or other
                                           ,IN v_image_description TEXT       -- some discription
                                           ,IN v_image_data        BYTEA      -- data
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
                               , v_image_type
                               , v_image_description
                               , v_image_data
                               );

END;
$$
LANGUAGE plpgsql;





--------------------------------------------------------------
-- insert in table images  не закончил
--------------------------------------------------------------

CREATE OR REPLACE PROCEDURE insert_images( IN valuesforinsert TEXT )
AS $$
BEGIN
EXECUTE 'INSERT INTO images(      id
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
                                (' || valuesforinsert || ')';
 
END;
$$
LANGUAGE plpgsql;

//##################################################################
//=================================================================#
// --------------------------------------------------------------- #
//  вариант 2 с возвратом даннах                                   #
// --------------------------------------------------------------- #
//=================================================================#
//##################################################################


/------------------- Вставка объекта [1]-------------------- 
-- insert objects --
CREATE OR REPLACE PROCEDURE insert_objects( 
                                            IN    v_object_type_str  TEXT     -- type: mandrel, pipe, billets
                                           ,IN    v_obj_number       TEXT
                                           ,IN    v_obj_generated_id TEXT
                                           ,INOUT v_maxObjectID      INTEGER  -- max(id) in table objects
                                         )
AS $$ 
BEGIN

       v_maxObjectID := (SELECT max(id) FROM objects ) + 1;
       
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

END;
$$ 
LANGUAGE plpgsql;


// ---- примеры запроса вставки в  ----
CALL insert_objects( 'mandrel'::TEXT,  'number014'::TEXT, '26-08-2021'::TEXT,          0::INTEGER);  
CALL insert_objects( 'pipe'::TEXT,     'number014'::TEXT, '26-08-2021'::TEXT,          0::INTEGER);  
CALL insert_objects( 'billet'::TEXT,   'number015'::TEXT, '26-08-2021 14:18:00'::TEXT, 0::INTEGER); 









// ===============================================================
//   Процедура возвращающая   max(id)  из таблицы objects;        --  SELECT  id  FROM objects WHERE id= IN ( max(id)as max_object_id);
// ===============================================================


-- Procedure -------
-- insert in table mandrels --
CREATE OR REPLACE PROCEDURE insert_mandrel( 
                                              IN    v_mandrel_diameter  FLOAT
                                            , IN    v_condition         BOOL
                                            , IN    v_last_detection    TIMESTAMP
                                            , INOUT v_maxObjectID       INTEGER
                                    )
                            
AS $$
BEGIN
       v_maxObjectID := (SELECT max(id) FROM objects );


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
                              
                              


END;
$$
LANGUAGE plpgsql;


// ------------------ sample 
CALL insert_mandrel(515.0, 1, '2021-09-01 08:00:01', 0 );




CREATE OR REPLACE PROCEDURE insert_mandrel( 
                                              IN    v_mandrel_diameter  FLOAT
                                            , IN    v_condition         BOOL
                                            , IN    v_last_detection    TIMESTAMP
                                            , INOUT v_maxObjectID       INTEGER
                                          )
                            
AS $$
BEGIN
       v_maxObjectID := (SELECT max(id) FROM objects );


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
                               , (SELECT max(id) FROM objects )
                               , v_mandrel_diameter
                               , v_condition
                               , v_last_detection 
                               );
                              
                              


END;
$$
LANGUAGE plpgsql;


// sample 



-----------------------------------------------------------
 --  insert in table mandrels_defects
 ------------------------------------------------------------


-- Procedure -------
-- insert in table mandrels --
CREATE OR REPLACE PROCEDURE insert_mandrel_defects( 
                                                       v_detected_timestamp TIMESTAMP
                                                     , v_defect_id          INTEGER
                                                     , v_position           FLOAT        
                                                     , v_size               FLOAT
                                                     , v_depth              FLOAT
                                                     , v_precision          FLOAT
                                                     , v_image_url          TEXT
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
                               , (select  max(id) as max_mandrel_id from mandrels m)
                               , v_defect_id
                               , v_position
                               , v_size
                               , v_depth
                               , v_precision
                               , v_image_url
                               );

END;
$$
LANGUAGE plpgsql;



-- sample:
CALL insert_mandrel_defects( '26-08-2021 08:00:05', 2, 501, 151, 9, -1, 'some path in system' );



//##################################################################
//=================================================================#
// --------------------------------------------------------------- #
//  вариант 3 с возвратом даннах                                   #
// --------------------------------------------------------------- #
//=================================================================#
//##################################################################


------------------- Вставка объекта + мандрел [1]-------------------- 
-- insert objects and mandrels in one quary--
CREATE OR REPLACE PROCEDURE insert_objects_and_mandrel( 
                                                         IN    v_object_type_str  TEXT     -- type: mandrel, pipe, billets
                                                       , IN    v_obj_number       TEXT
                                                       , IN    v_obj_generated_id TEXT
                                                       
                                                       , IN    v_mandrel_diameter FLOAT
                                                       , IN    v_condition        BOOL
                                                       , IN    v_last_detection   TIMESTAMP
                                                       
                                                       , INOUT v_maxObjectID      INTEGER -- max(id) in table objects
                                                       , INOUT v_maxMandrelID     INTEGER -- max(id) in table mandrels 
                                         )
AS $$ 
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


END;
$$ 
LANGUAGE plpgsql;


// ---- примеры запроса вставки в таблицы objects_and_mandrel ----
CALL insert_objects_and_mandrel( 'mandrel'::TEXT,  'number014'::TEXT, '26-08-2021'::TEXT, 508.8::FLOAT, TRUE::BOOL,  '26-08-2021 08:00:04.508'::TIMESTAMP,   0::INTEGER, 0::INTEGER);  


------------------------------------------------------------
--  insert in table mandrels_defects
------------------------------------------------------------


-- Procedure -------
-- insert in table mandrels --
CREATE OR REPLACE PROCEDURE insert_mandrel_defects( 
                                                       IN v_detected_timestamp TIMESTAMP
                                                     , IN v_mandrel_id         INTEGER
                                                     , IN v_defect_id          INTEGER
                                                     , IN v_position           FLOAT        
                                                     , IN v_size               FLOAT
                                                     , IN v_depth              FLOAT
                                                     , IN v_precision          FLOAT
                                                     , IN v_image_url          TEXT
                                                     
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

END;
$$
LANGUAGE plpgsql;



-- sample:
CALL insert_mandrel_defects( '26-08-2021 08:00:05'::TIMESTAMP, 2::INTEGER, 501::FLOAT, 151::FLOAT, 9::FLOAT, -1::FLOAT, 'some path in system'::text, 107::INTEGER );
CALL insert_mandrel_defects( '26-08-2021 08:00:05', 2, 501, 151, 9, -1, 'some path in system', 107 );



--------------------------------------------------------------
-- insert in table images
--------------------------------------------------------------

CREATE OR REPLACE PROCEDURE insert_images(  IN v_object_id         INTEGER    -- object id from table objects
                                           ,IN v_image_name        TEXT       -- type: mandrel, pipe, billets
                                           ,IN v_image_size        INTEGER    -- size in bytes
                                           ,IN v_image_heigth      INTEGER    -- heigth in pixels
                                           ,IN v_image_width       INTEGER    -- width in pixels
                                           ,IN v_image_channels    INTEGER    -- for rgba = 4
                                           ,IN v_image_type        TEXT       -- type of image : PNG, JPG or other
                                           ,IN v_image_description TEXT       -- some discription
                                           ,IN v_image_data        BYTEA      -- data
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

END;
$$
LANGUAGE plpgsql;


