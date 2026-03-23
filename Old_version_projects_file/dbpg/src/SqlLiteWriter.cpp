#include <dbpg/SqlLiteWriter.h>
#include <libcommon/tmk_assert.h>
#include <log/trace.h>
#include <log/meta.h>
#include <storage/service_pack.h>
#include <dbpg/TransactionGuard.h>

#include <boost/numeric/conversion/cast.hpp> // for numeric_cast
#include <fmt/format.h>

namespace tmk
{

namespace dbpg
{


SqlLiteWriter::SqlLiteWriter():SqlLiteWriter(std::string(), tmk::types::Type_ofCompress::COMPRESSION_TYPE_NOTDEFINED) 
{

}; // end copy constructor SqlLiteWriter()


SqlLiteWriter::SqlLiteWriter(   const std::string& path, 
                                tmk::types::Type_ofCompress compressed_type)
                                    :   _nameDB(path),
                                        _compressed_type(compressed_type), 
                                        _pDB(nullptr),
                                        _cur_index(0)
{
    if(!_nameDB.empty())
    {
        initDB();
    }
} // end copy constructor SqlLiteWriter()


 SqlLiteWriter::~SqlLiteWriter()
{
    closeDB();
}; // end copy destructor SqlLiteWriter()

    
SqlLiteWriter::SqlLiteWriter(SqlLiteWriter&& other)
  :   _pDB(other._pDB)
    , _nameDB(std::move(other._nameDB))
    , _compressed_type(std::move(other._compressed_type))
{
    _cur_index.store(other._cur_index.load());
    other._pDB = nullptr;
} // end copy constructor  SqlLiteWriter()


SqlLiteWriter& SqlLiteWriter::operator=(SqlLiteWriter&& other)
{
    closeDB();
    _pDB = other._pDB;
    _nameDB = std::move(other._nameDB);
    _cur_index.store(other._cur_index.load());
    other._pDB = nullptr;
    return *this;
} // end func operator=()


void SqlLiteWriter::initDB(/*sqlite3*& pDB,const std::string& nameDB*/)
{
  int exit = 0;
  exit = sqlite3_open(_nameDB.c_str(), &_pDB);
  COMMON_ASSERT(exit==0,true,"Error open DB: {0} error code {1}",_nameDB,exit);
  TRACE(INFO,"Opened Database %s Successfully!",_nameDB);
  createTable_data();
  createTable_version();
  insertData_tab_version(CurrVersion);
} // end func: initDB()

/*
void SqlLiteWriter::closeDB(//sqlite3* pDB
                           ) 
{
    if (_pDB!=nullptr)
    {
        sqlite3_close(_pDB);
        _pDB = nullptr;
    }
} // end func closeDB()
*/



void SqlLiteWriter::closeDB() 
{

    int rc = 0;
    if (_pDB!=nullptr)
    {
        rc = sqlite3_close(_pDB);

        if (rc == SQLITE_BUSY) 
        {
            TRACE_N_CONSOLE(WARNING,"[SqlLiteWriter] in func: closeDB cant close db ");
        }

        if (rc == SQLITE_OK)
        {
            TRACE_N_CONSOLE(INFO,"DB closed  properly, all ok ");
        }    
        _pDB = nullptr;
    }
} // end func closeDB()

bool SqlLiteWriter::createTable(const std::string& sql )
{
  bool result = true;
  int exit = 0;
  char* messaggeError = nullptr;
  FINALLY(
      if(messaggeError != nullptr)
      {
          sqlite3_free(messaggeError);
      }
  );
  try {
    
    // db  - pointer on DB 
    // sql - command for DB
    exit = sqlite3_exec(_pDB, sql.c_str(), NULL, 0, &messaggeError);
    COMMON_ASSERT(exit == SQLITE_OK,true,"Error Create Table : {0}",(messaggeError == nullptr ? (const char*)("no error message") : (const char*)(messaggeError) ));
    TRACE(INFO,"Table with sql \n%s\n in db %s created Successfully",sql,_nameDB);
    
  }
  catch(...){
    TRACE_N_CONSOLE(WARNING,"Error in func: %s, error Message: %s", (messaggeError == nullptr ? "no error message" : messaggeError) );
    throw;
    //fmt::print(fg(fmt::color::green) | fmt::emphasis::bold,"\nError in func: bool createTable(sqlite3* db, const std::string& sql), error Message: {}", messaggeError);
  }
  return result;
}


bool SqlLiteWriter::createTable_version() {

    std::string sql = 
        "create table if not exists table_version ("
        "   id                 INTEGER NOT NULL,"
        "   version            INTEGER NOT NULL"                          
        ");";
    return createTable(sql);
}


bool SqlLiteWriter::createTable_data()
{
    std::string sql = 
        "create table if not exists table_data ("
        "   id                 INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"      // +
        //"   frameID            INTEGER NOT NULL,"                                // + 
        //"   cameraID           INTEGER NOT NULL,"                                // + 
        //"   compressed_type    INTEGER NOT NULL,"                                // + 
        "   timestamp          INTEGER NOT NULL,"                                // + 
        //"   time_ms            INTEGER NOT NULL,"                                // + 
        //"   time_nanosec       INTEGER NOT NULL,"                                // +
        "   time_text          TEXT NOT NULL,   "                                // for DEBUG
        "   sync_info          INTEGER NOT NULL,"                                // +
        //"   reserved           INTEGER,         "                                // +
        "   size               INTEGER NOT NULL,"                                // +
        // commented for debug"   data               BLOB NOT NULL    "                                // +
        "   data               BLOB  NOT NULL   "                                // +
        ");";
    return createTable(sql);
} // end func createTable_data()




void  SqlLiteWriter::delete_record(const std::string& tab_name, size_t id) {
    // const char *zSql = "DELETE FROM table_version WHERE id = 1";
    std::string sql = fmt::v7::format("DELETE FROM {0} WHERE id = {1};",tab_name,id);
    std::string error_str("no error");
    int rc;
    char *err_msg = nullptr;
    // Execute SQL statement
    rc = sqlite3_exec( _pDB, sql.c_str(), 0, 0, &err_msg);
    //--- check what all ok ---

    if (rc == SQLITE_OK)
    {
        TRACE_N_CONSOLE(WARNING,"delete_record properly, all ok ");
    }
    else   
    {
        TRACE_N_CONSOLE(INFO,"cant delete_record properly, error code %d",rc);
    }   

    if(err_msg!=nullptr)
    {
        error_str = fmt::v7::format("{0}",err_msg);
    }
    FINALLY(if(err_msg) sqlite3_free(err_msg););
    COMMON_ASSERT(rc == SQLITE_OK,true,"SQL error: {0}\n", error_str);
}


int  SqlLiteWriter::insertData_tab_version(const size_t version/*, const std::string& tab_name*/) {

    // --- delete 1 record ---
    std::string tab_name_version ("table_version"); 
    
    delete_record(tab_name_version, 1);
    const char *zSql = "INSERT INTO table_version(id, version) VALUES(?, ?)";
    //sqlite3_open(nameDB.c_str(), &db);
    sqlite3_stmt *pStmt = nullptr;
    int rc;
    do {
        // Compile the INSERT statement into a virtual machine. 
        rc = sqlite3_prepare(
                                _pDB     // Database handle
                              , zSql     // SQL statement, UTF-8 encoded 
                              , -1       // Maximum length of zSql in bytes.
                              , &pStmt   // OUT: Statement handle
                              , 0        // OUT: Pointer to unused portion of zSql 
                            );
        if( rc!=SQLITE_OK )
        {
           TRACE_N_CONSOLE(WARNING,"can't make stmt in insertData_tab_version() something bad !!! sql: %s ", zSql);
           return rc;
        }


        if (rc==SQLITE_OK ) 
        {
            TRACE_N_CONSOLE(INFO,"[SQLiteWriter] : :made stmt in insertData_tab_version(), all ok ");
        }

        // NOTE: variables are numbered from left to right from 1 upwards.
        // Passing 0 as the second parameter of an sqlite3_bind_XXX() function
        // is an error.

        sqlite3_bind_int64(pStmt, 0, 1);
        sqlite3_bind_int64(pStmt, 1, version);

        // Call sqlite3_step() to run the virtual machine. Since the SQL being
        // executed is not a SELECT statement, we assume no data will be returned.
        // 
        rc = sqlite3_step(pStmt);

        /*
        if (rc!=SQLITE_ROW) 
        {
        //  fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nWe will use port: {}", rc);
        
        }
        */
        if (rc==SQLITE_DONE )
        {
           TRACE_N_CONSOLE(INFO,"[SQLiteWriter] : SQLITE_DONE: write data in tab_version in DB completed");
        }

        rc = sqlite3_finalize(pStmt);


      //  Finalize the virtual machine. This releases all memory and other
      //  resources allocated by the sqlite3_prepare() call above.
      //      
        
      // std::cout << "Data Saved Successfully!" << std::endl;
      // rem for commit
    } while( rc == SQLITE_SCHEMA );
  return rc;

} // end func insertData_tab_version()


int SqlLiteWriter::insertData_tab_service(    
      std::string& error_msg                        // possible error DB, can return info about state DB commit
    , const std::string& type_data                  // type of data in DB: "RAW", "PNG", "JPEGXR", "DAT", "LZMA", "PBM"
    , const bool   compressed_lzma                  // sign what data compressed in lzma
    , const size_t width                            // width  of picture in pixels
    , const size_t height                           // height of picture in pixels
    , const std::string& pixel_format               // example "BW", "GRAY8", "GRAY12", "GRAY16", "GRAYALPHA16", RGB16_555, итд     
    , const int channels                            // for RGB, channels = 3, for RAW data = 1
    , const size_t bits_per_pixel                   // for RGB = 24
    , const std::string& tab_name                   // name of table default name: tab_name = "table_service"
    , uint32_t cameraId
)
{
    int result = -1;
    char *err_msg = nullptr;
    FINALLY(
        if(err_msg!=nullptr)
        {
            sqlite3_free(err_msg);
        }
    );
    int rc;
    // std::string str_id        = "1";
//    std::string str_type_data = tmk::service_func::make_affixes(type_data);
//    std::string str_compressed_lzma = (compressed_lzma) ? "'true'" : "'false'";
//    std::string str_width  = boost::lexical_cast<std::string>(width);
//    std::string str_height = boost::lexical_cast<std::string>(height);
//    std::string str_pixel_format   =  tmk::service_func::make_affixes(pixel_format);
//    std::string str_channels       = boost::lexical_cast<std::string>(channels);
//    std::string str_bits_per_pixel = boost::lexical_cast<std::string>(bits_per_pixel);

    std::string sql = fmt::v7::format( "INSERT INTO {0} (type_data, compressed_lzma, width, height, pixel_format, channels, bits_per_pixel,camera_id)\
                                    VALUES(\
             '{1}','{2}',{3},{4},'{5}',{6},{7},{8});",
             tab_name,type_data,(compressed_lzma) ? "true" : "false",width,height,pixel_format,channels,bits_per_pixel,cameraId );

//    std::string sql = "INSERT INTO " +  tab_name + "(type_data, compressed_lzma, width, height, pixel_format, channels, bits_per_pixel) " +
//        " VALUES(" +
//             //str_id              + ", " +
//             str_type_data       + ", " +
//             str_compressed_lzma + ", " + 
//             str_width           + ", " +
//             str_height          + ", " +
//             str_pixel_format    + ", " +
//             str_channels        + ", " +
//             str_bits_per_pixel  + 
//         ");";
    
    rc = sqlite3_exec(_pDB, sql.c_str(), 0, 0, &err_msg);
    if (rc != SQLITE_OK ) {
        TRACE_N_CONSOLE(WARNING,"Some error happend in DB : %s",err_msg == nullptr ? "no data " : err_msg);
      

      error_msg = err_msg;
      result = rc;
      return result;
    }
    TRACE(INFO,"service data saved in DB \"%s\" for camera %d",_nameDB,cameraId);
    return result;
} // end func insertData_tab_service()

SqlLiteWriter::operator sqlite3 *()const
{
    return _pDB;
} // end func operator sqlite3 *()


// read data from service table
int SqlLiteWriter::load_TableService( 
      const std::string& t_tab_name   // name of the service table
    , const size_t  id                // index id record from db
    , std::string& t_type_data        // type of stored data in DB SQLite, example: JPEGXR, RAW, PNG, KEYPOINT or other data...
    , bool&        t_compressed_lzma  // sign what in DB stored data compressed by lzma
    , size_t&      t_width            // width of the image in pixels
    , size_t&      t_height           // height of the image in pixels
    , std::string& t_pixel_format     // format of the pixel of image, example: BW, GRAY8, GRAY16, RGB24, 
    , size_t&      t_channels         // number channels in image, example : BW - 1 channel, GRAY8 - 1 channel, GRAYALPHA16 - 2 channel, RGB24 - 3 channel
    , size_t&      t_bits_per_pixel    // number bits per pixel, example : BW - 8 bit, GRAY8 - 8 bit, GRAYALPHA16 - 8 bit, GRAY16 - 16 bit
    )
{

  // --- define query
  // std::string sql =  "SELECT time_ms, time_nanosec, time_text, sync_info, reserved, data  FROM table_data WHERE id = ?";
  std::string sql =  "SELECT type_data, compressed_lzma, width, height, pixel_format, channels, bits_per_pixel FROM " + t_tab_name  + " WHERE id = ?";
  sqlite3_stmt *pStmt;
  int rc;

    do {
          // Compile the SELECT statement into a virtual machine. 
          rc = sqlite3_prepare(_pDB, sql.c_str(), -1, &pStmt, 0);
          if( rc!=SQLITE_OK ) {
            return rc;
          }

          // Bind the id to the SQL variable. 
          sqlite3_bind_int64(pStmt, 1, id);

          // Run the virtual machine. We can tell by the SQL statement that
          // at most 1 row will be returned. So call sqlite3_step() once
          // only. Normally, we would keep calling sqlite3_step until it
          // returned something other than SQLITE_ROW.
          //
          rc = sqlite3_step(pStmt);
          if( rc==SQLITE_ROW ) {

              std::basic_string<unsigned char> temp_type_data = sqlite3_column_text(pStmt, 0);
              t_type_data       = std::string( temp_type_data.begin(), temp_type_data.end() );

              // read bool sign 
              size_t t_sign_lzma = sqlite3_column_int64(pStmt, 1);
              t_compressed_lzma = (t_sign_lzma)?  true : false;

              t_width  = sqlite3_column_int64(pStmt, 2);
              t_height = sqlite3_column_int64(pStmt, 3);

              std::basic_string<unsigned char> temp_pixel_format = sqlite3_column_text(pStmt, 4);
              t_pixel_format = std::string( temp_pixel_format.begin(), temp_pixel_format.end() );

              t_channels = sqlite3_column_int64(pStmt, 5);
              t_bits_per_pixel = sqlite3_column_int64(pStmt, 6);
          }

          // Finalize the statement (this releases resources allocated by
          // sqlite3_prepare() ).
          //
          rc = sqlite3_finalize(pStmt);

          // If sqlite3_finalize() returned SQLITE_SCHEMA, then try to execute
          // the statement all over again.
          //
    } while( rc==SQLITE_SCHEMA );

    return rc;

} // end load_TableService()

// result int  - it's a error code from DB
int  SqlLiteWriter::read_tab_version(size_t& version /*, const std::string& tab_name*/){
     
      std::string sql =  "SELECT version FROM table_version WHERE id = 1";
      // std::string sql =  "SELECT version FROM" + tab_name + " WHERE id = ?";
      sqlite3_stmt *pStmt;
      int rc;
      uint64_t id = 1; // record id, from where we'll read data
      
    do
    {
        // Compile the SELECT statement into a virtual machine. 
        rc = sqlite3_prepare(_pDB, sql.c_str(), -1, &pStmt, 0);
        if( rc!=SQLITE_OK ){
        	return rc;
        }
        // Bind the id to the SQL variable. 
        sqlite3_bind_int64(pStmt, 1, id);
        // Run the virtual machine. We can tell by the SQL statement that
        // at most 1 row will be returned. So call sqlite3_step() once
        // only. Normally, we would keep calling sqlite3_step until it
        // returned something other than SQLITE_ROW.
        //
        rc = sqlite3_step(pStmt);
        if( rc==SQLITE_ROW )
        {
          version      = sqlite3_column_int64(pStmt, 0);
        }
        // Finalize the statement (this releases resources allocated by
        // sqlite3_prepare() ).
        //
        // rc = sqlite3_finalize(pStmt);   // double finalize
        // If sqlite3_finalize() returned SQLITE_SCHEMA, then try to execute
        // the statement all over again.
        //
    } while( rc==SQLITE_SCHEMA );
    return rc;
} // end func read_tab_version()


 // Read a blob from database db. Return an SQLite error code.
int SqlLiteWriter::readBlob(
      const size_t   id                 // index id from db
    , uint64_t&      t_time_ms          // time in milliseconds
    , uint64_t&      t_time_nanosec     // time in nanosec
    , std::string&   t_time_text        // time in text for debug : "2021-10-28 08:00:00"
    , uint64_t&      t_sync_info        // info about sync
    , uint64_t&      t_reserved         // reserved
    , void*          t_pbuffer          // pbuffer  -  pointer to blob of data
    , size_t&        t_buf_size         // buf_size - length of data pointed to by pbuffer in bytes, example: 15425 bytes
)
{
    //std::string sql =  "SELECT  data  FROM table_data WHERE id = ?";
    std::string sql =  "SELECT time_ms, time_nanosec, time_text, sync_info, reserved, data  FROM table_data WHERE id = ?";
    sqlite3_stmt *pStmt;
    int rc;

    // In case there is no table entry for key zKey or an error occurs,
    // set *_pbuffer and _buf_size to 0 now.
    //
    //t_pbuffer = nullptr; // don't make t_pbuffer = nullptr, !!!!
    t_buf_size = 0;

  do
  {
      // Compile the SELECT statement into a virtual machine. 
      rc = sqlite3_prepare(_pDB, sql.c_str(), -1, &pStmt, 0);
      if( rc!=SQLITE_OK ){
      	return rc;
      }
      // Bind the id to the SQL variable. 
      sqlite3_bind_int64(pStmt, 1, id);
      // Run the virtual machine. We can tell by the SQL statement that
      // at most 1 row will be returned. So call sqlite3_step() once
      // only. Normally, we would keep calling sqlite3_step until it
      // returned something other than SQLITE_ROW.
      //
      rc = sqlite3_step(pStmt);
      if( rc==SQLITE_ROW )
      {
        t_time_ms      = sqlite3_column_int64(pStmt, 0);
        t_time_nanosec = sqlite3_column_int64(pStmt, 1);
        std::basic_string<unsigned char> temp = sqlite3_column_text(pStmt, 2);
        t_time_text = std::string( temp.begin(), temp.end() );
        //std::string res_str(reinterpret_cast<const char*>(pStmt, 3));
        //t_time_text = res_str;
        t_sync_info = sqlite3_column_int64(pStmt, 3);
        t_reserved  = sqlite3_column_int64(pStmt, 4);

          // The pointer returned by sqlite3_column_blob() points to memory
          // that is owned by the statement handle (pStmt). It is only good
          // until the next call to an sqlite3_XXX() function (e.g. the
          // sqlite3_finalize() below) that involves the statement handle.
          // So we need to make a copy of the blob into memory obtained from
          // malloc() to return to the caller.
          //
          t_buf_size = sqlite3_column_bytes(pStmt, 5);
          // t_pbuffer  = (unsigned char *)malloc(t_buf_size);   // we have const t_pbuffer allocated above this func
         memcpy((unsigned char*)t_pbuffer, (unsigned char*) sqlite3_column_blob(pStmt, 5), t_buf_size);
      }

      // Finalize the statement (this releases resources allocated by
      // sqlite3_prepare() ).
      //
      rc = sqlite3_finalize(pStmt);

      // If sqlite3_finalize() returned SQLITE_SCHEMA, then try to execute
      // the statement all over again.
      //
  } while( rc==SQLITE_SCHEMA );

    return rc;
} // end func readBlob()


// function create list of id of existing records in table in DB
// sqlite3* db          - pointer for SQLite 
// vec_record_id        - container for record_id
// size_t  t_rec_from   - record of end range from which we will load files with blob data
// size_t  t_rec_to     - record of start range from which we will load files with blob data
void SqlLiteWriter::read_list_record_id(sqlite3* db, std::vector<size_t>& vec_record_id, size_t  t_rec_from, size_t  t_rec_to) 
{
    std::string min_id =  std::to_string(t_rec_from);
    std::string max_id =  std::to_string(t_rec_to);
  
    std::string sql;
  
    // check what kind sql query we'll use
    if ((t_rec_from  == t_rec_to)) {
        sql = "SELECT id FROM table_data WHERE id = " +  min_id + ";";
    }
  
    else if ((t_rec_from > 0)  && (t_rec_to > 0)) {
        sql = "SELECT id FROM table_data WHERE id >= " +  min_id + " AND id <= " + max_id + ";";
    }
  
    else if ((t_rec_from == 0)  && (t_rec_to > 0)) {
        min_id = "1";
        sql = "SELECT id FROM table_data WHERE id >= " +  min_id + " AND id <= " + max_id + ";";
    }
  
    else if ((t_rec_from > 0) && (t_rec_to == 0)) { 
    sql = "SELECT id FROM table_data WHERE id >= " +  min_id + ";";
    }
  
  
    else if ((t_rec_from = 0) && (t_rec_to == 0)) { 
    sql = "SELECT id FROM table_data;";
    }
  
    // sql = "SELECT id FROM table_data WHERE id >= " +  min_id + "AND id <= " + max_id + ";";
    // std::string sql = "SELECT id FROM table_data WHERE id >= " +  min_id + "AND id <= " + max_id + ";";
    // std::string sql = "SELECT id FROM table_data;";
  
    sqlite3_stmt* stmt;
  
    if ( sqlite3_prepare(db, sql.c_str(), -1, &stmt, NULL)==  SQLITE_OK) 
    {
        int execCode = 0;
        while (true)
        {
            execCode = sqlite3_step(stmt);
             if(execCode == SQLITE_ROW) 
             {
                vec_record_id.push_back((size_t)(sqlite3_column_int(stmt,0)));
             }
             else
             {
                if(execCode == SQLITE_DONE) {break;}
             }
        }
    }

} // end func read_list_record_id()


int SqlLiteWriter::writeBlob(
     uint64_t           t_compressed_type
    , uint64_t           t_timestamp         // time in milliseconds
    , const std::string& t_time_text         // time in text for debug : "2021-10-28 08:00:00"
    , uint64_t           t_sync_info         // info about sync
    , const void*        t_pbuffer           // pbuffer  -  pointer to blob of data
    , size_t             t_buf_size          // buf_size - length of data pointed to by pbuffer in bytes, example: 15425 bytes
) 
{
    _cur_index++;
    TransactionGuard guard(_pDB);
    /*
    "   id                 INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"      // +
        "   timestamp          INTEGER NOT NULL,"                                // + 
        "   time_text          TEXT NOT NULL,   "                                // for DEBUG
        "   sync_info          INTEGER NOT NULL,"                                // +
        "   size               INTEGER NOT NULL,"                                // +
        "   data               BLOB NOT NULL    "                                // +
        ");
    */
    constexpr const char* data_Sql = "INSERT INTO table_data( \
                        timestamp, time_text, sync_info,    \
                        size, data) VALUES(?,?,?,?,?);";
    
    sqlite3_stmt *pStmt = nullptr;
    int rc;
    //sqlite3_int64 row_id= -1;
    do {
        
      // Compile the INSERT statement into a virtual machine. 
        rc = sqlite3_prepare(
                                _pDB     // Database handle
                              , data_Sql     // SQL statement, UTF-8 encoded 
                              , -1       // Maximum length of zSql in bytes.
                              , &pStmt   // OUT: Statement handle
                              , 0        // OUT: Pointer to unused portion of zSql 
                            );
        if( rc!=SQLITE_OK ){
            return rc;
        }
/*
        sqlite3_bind_int64(pStmt, 1, boost::numeric_cast<int64_t>(t_frameID));
        sqlite3_bind_int64(pStmt, 2, boost::numeric_cast<int64_t>(t_cameraID));
        sqlite3_bind_int64(pStmt, 3, boost::numeric_cast<int64_t>(t_compressed_type));*/
        sqlite3_bind_int64(pStmt, 1, boost::numeric_cast<int64_t>(t_timestamp));
 /*       sqlite3_bind_int64(pStmt, 5, boost::numeric_cast<int64_t>(t_time_ms));
        sqlite3_bind_int64(pStmt, 6, boost::numeric_cast<int64_t>(t_time_nanosec));*/
        sqlite3_bind_text (pStmt, 2, t_time_text.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int64(pStmt, 3, boost::numeric_cast<int64_t>(t_sync_info));
        /*sqlite3_bind_int64(pStmt, 9, boost::numeric_cast<int64_t>(t_reserved));*/
        sqlite3_bind_int64(pStmt, 4, boost::numeric_cast<int64_t>(t_buf_size));
        sqlite3_bind_blob64(pStmt,5, (char*)t_pbuffer, t_buf_size, SQLITE_STATIC);

        // Call sqlite3_step() to run the virtual machine. Since the SQL being
        // executed is not a SELECT statement, we assume no data will be returned.
        // 
        rc = sqlite3_step(pStmt);

        //if (rc==SQLITE_ROW) {
        //    row_id= sqlite3_column_int64(pStmt, 0);
        //}
        //COMMON_ASSERT(row_id>0,true,"failed to get appropriate row_id");
        rc = sqlite3_finalize(pStmt);
        pStmt = nullptr;
        
        //if (rc==SQLITE_ROW) {
        //    row_id= sqlite3_column_int64(pStmt, 0);
        //}
        //COMMON_ASSERT(row_id>0,true,"failed to get appropriate row_id");
        rc = sqlite3_finalize(pStmt);
       //  sqlite3_exec(db, "COMMIT", NULL, NULL, NULL);

       //  If sqlite3_finalize() returned SQLITE_SCHEMA, then try to execute
       //  the statement again.
       // 
        
        // std::cout << "Data Saved Successfully!" << std::endl;
        // rem for commit
    } while( rc == SQLITE_SCHEMA );
    guard.Commit();
    return rc;
} // end func writeBlob()


tmk::types::Type_ofCompress SqlLiteWriter::get_compressed_type() const {
    return _compressed_type;
}


size_t SqlLiteWriter::get_cur_index() const {
    return _cur_index.load();
}


//void SqlLiteWriter::set_cur_index(const size_t& t_cur_index) {
//    _cur_index.store(t_cur_index);
//}


} // end namespace tmk
} // end namespace dbpg
