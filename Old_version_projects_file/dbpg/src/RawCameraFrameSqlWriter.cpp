//----------------------------------------------------------------
// DELETE this file from repository: RawCameraFrameSqlWriter.cpp !!!
// this is inheritance from v2/demo
//---------------------------------------------------------------

#include <dbpg/RawCameraFrameSqlWriter.h>
#include <libcommon/tmk_assert.h>
#include <dbpg/TransactionGuard.h>
#include <boost/lexical_cast.hpp>
#include <chrono>
#include <fmt/format.h>
#include <fmt/chrono.h>
#include <algorithm>
#include <storage/ImageInfoExtension.h>
namespace tmk
{
using types::Type_ofCompress;
namespace dbpg
{

using namespace std::chrono_literals;

RawCameraFrameSqlWriter::RawCameraFrameSqlWriter(   const std::string& path, 
                                                    Type_ofCompress compressed_type,
                                                    const std::string& dataprefix,
                                                    size_t cameras_num
                                                    )
                                        :   SqlLiteWriter(path,compressed_type),
                                            _cameras_num(cameras_num) ,
                                            _dataPrefix(dataprefix)
{
    createRawFrameIndexTable();
    createTable_Service();
    
}

RawCameraFrameSqlWriter::RawCameraFrameSqlWriter(RawCameraFrameSqlWriter&& other):
                                            //_type_data(other._type_data),
                                            //_width(other._width)         ,
                                            //_height(other._height)        ,
                                            //_pixel_format(other._pixel_format)  ,
                                            //_channels(other._channels)      ,
                                            //_bits_per_pixel(other._bits_per_pixel),
                                            SqlLiteWriter(std::move(other)),
                                            _cameras_num(other._cameras_num),
                                            _dataPrefix(std::move(other._dataPrefix))
{
    std::unique_lock lock(other._registeredCamerasMtx);
    _RegisteredCameraIds.swap(other._RegisteredCameraIds);
    _num_of_registeredCameras.store(_num_of_registeredCameras.load());
}

RawCameraFrameSqlWriter& RawCameraFrameSqlWriter::operator=(RawCameraFrameSqlWriter&& other)
{
    std::unique_lock lock(other._registeredCamerasMtx);
    std::unique_lock lock1(_registeredCamerasMtx);
    _RegisteredCameraIds.swap(other._RegisteredCameraIds);
    _num_of_registeredCameras.store(_num_of_registeredCameras.load());
    _cameras_num = other._cameras_num;
    _dataPrefix = std::move(other._dataPrefix);
    SqlLiteWriter::operator=(std::move(other));
    return *this;
}

void RawCameraFrameSqlWriter::createRawFrameIndexTable()
{
    std::string sql = 
        "create table if not exists table_raw_frame_index ("
        "   id                 INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"      // +
        "   data_id            INTEGER NOT NULL, "
        "   frame_id            INTEGER NOT NULL,"                                // + 
        "   camera_id           INTEGER NOT NULL,"                                // + 
        "   compressed_type    INTEGER NOT NULL,"                                // + 
        "   timestamp          INTEGER NOT NULL,"                                // + 
        "   time_ms            INTEGER NOT NULL,"                                // + 
        "   time_nanosec       INTEGER NOT NULL,"                                // +
        "   time_text          TEXT NOT NULL,   "                                // for DEBUG
        "   sync_info          INTEGER NOT NULL,"                                // +
        "   reserved           INTEGER"                                // +
        ");";
    COMMON_ASSERT(createTable(sql),true,"Error exec sql script for db {0} \n{1}",this->_nameDB,sql);
}


void RawCameraFrameSqlWriter::createTable_Service()
{
    //----------------------------------- create service table [1]---------------------------
    // --- with info about data stored in this DB ------
  
    std::string sql = 
        "create table if not exists table_service ("
        "   id                 INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT, "      // +
        "   type_data          TEXT NOT NULL,    "                                // + 
        "   compressed_lzma    BOOL NOT NULL,    "                                // +
        "   width              INTEGER NOT NULL, "                                // +
        "   height             INTEGER NOT NULL, "                                // +
        "   pixel_format       TEXT NOT NULL,    "                                // +
        "   channels           INTEGER NOT NULL, "
        "   bits_per_pixel     INTEGER NOT NULL,  "
        "   camera_id           INTEGER NOT NULL"
        //"   raw_device_hdr     BLOB NOT NULL,"
        //"   raw_device_hdr_size INTEGER NOT NULL"
        ");";
    COMMON_ASSERT(createTable(sql),true,"Error exec sql script for db {0} \n{1}",this->_nameDB,sql);
    //----------------------------------- create service table [2]---------------------------
} // end func createTable_Service()

void RawCameraFrameSqlWriter::CheckAndRegisterCamera(const tmk::capture::FrameHeader& frameHeader)
{
    if(_num_of_registeredCameras.load()<_cameras_num)
    {
        std::unique_lock lock(_registeredCamerasMtx);
        if(std::count_if(   _RegisteredCameraIds.begin(),
                            _RegisteredCameraIds.end(),
                            [&](auto exists_id)->bool{return exists_id == frameHeader.cameraId;}) == 0)
        {
            auto IInfo= tmk::saver_SQLite::ImageInfoExtension::CreateFromFrameHeader(frameHeader);
            std::string msg;
            insertData_tab_service( msg,
                                    _dataPrefix,
                                    _compressed_type==Type_ofCompress::COMPRESSION_TYPE_LZMA,
                                    frameHeader.width,
                                    frameHeader.height,
                                    tmk::types::ImageInfo::PixelFormat2String(IInfo.pixelFormat),
                                    IInfo.channels,
                                    IInfo.bit_depth,
                                    std::string("table_service"),
                                    frameHeader.cameraId);
            _RegisteredCameraIds.push_back(frameHeader.cameraId);
            _num_of_registeredCameras++;
        }
    }
}

void RawCameraFrameSqlWriter::writeBlobRawGige(
        const tmk::capture::FrameHeader& frameHeader,
        const void*        t_pbuffer,              // pbuffer  -  pointer to blob of data
        size_t             t_buf_size             // buf_size - length of data pointed to by pbuffer in bytes, example: 15425 bytes
    ) 
{
    CheckAndRegisterCamera(frameHeader);
    _cur_index++;
    auto tp_ns=std::chrono::nanoseconds(frameHeader.timestamp);
    auto tp = std::chrono::system_clock::time_point(tp_ns);
    auto secs_whole = std::chrono::duration_cast<std::chrono::seconds>(tp_ns);
    auto ms_whole = std::chrono::duration_cast<std::chrono::milliseconds>(tp_ns);
    auto ms_fractional_as_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(tp_ns - ms_whole);
    auto secs_fractional_as_float = std::chrono::duration<float,std::chrono::seconds::period>(tp_ns-std::chrono::duration_cast<std::chrono::minutes>(tp_ns));
    std::string time_str = fmt::v7::format("{0:%Y-%m-%d %H:%M}:{1:2.6f}",tp,secs_fractional_as_float.count());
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
    /*
    "   id                 INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"      // +
        "   data_id            INTEGER NOT NULL "
        "   frameID            INTEGER NOT NULL,"                                // + 
        "   cameraID           INTEGER NOT NULL,"                                // + 
        "   compressed_type    INTEGER NOT NULL,"                                // + 
        "   timestamp          INTEGER NOT NULL,"                                // + 
        "   time_ms            INTEGER NOT NULL,"                                // + 
        "   time_nanosec       INTEGER NOT NULL,"                                // +
        "   time_text          TEXT NOT NULL,   "                                // for DEBUG
        "   sync_info          INTEGER NOT NULL,"                                // +
        "   reserved           INTEGER"                                //
    */
    constexpr const char* key_data_Sql = "INSERT INTO table_raw_frame_index( \
                        data_id, frame_id, camera_id,    \
                        compressed_type,timestamp,time_ms,\
                        time_nanosec,time_text,sync_info,reserved) VALUES(?,?,?,?,?,?,?,?,?,?);";
    //sqlite3_open(nameDB.c_str(), &db);
    sqlite3_stmt *pStmt = nullptr;
    int rc;
    sqlite3_int64 row_id= -1;
    do {
        
      // Compile the INSERT statement into a virtual machine. 
        rc = sqlite3_prepare(
                                _pDB     // Database handle
                              , data_Sql     // SQL statement, UTF-8 encoded 
                              , -1       // Maximum length of zSql in bytes.
                              , &pStmt   // OUT: Statement handle
                              , 0        // OUT: Pointer to unused portion of zSql 
                            );
        COMMON_ASSERT(rc==SQLITE_OK,true,"statement sqlite3_prepare failed for \n{0}",data_Sql);
/*
        sqlite3_bind_int64(pStmt, 1, boost::lexical_cast<int64_t>(t_frameID));
        sqlite3_bind_int64(pStmt, 2, boost::lexical_cast<int64_t>(t_cameraID));
        sqlite3_bind_int64(pStmt, 3, boost::lexical_cast<int64_t>(t_compressed_type));*/
        sqlite3_bind_int64(pStmt, 1, boost::numeric_cast<int64_t>(frameHeader.timestamp));
 /*       sqlite3_bind_int64(pStmt, 5, boost::lexical_cast<int64_t>(t_time_ms));
        sqlite3_bind_int64(pStmt, 6, boost::lexical_cast<int64_t>(t_time_nanosec));*/
        sqlite3_bind_text (pStmt, 2, time_str.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int64(pStmt, 3, boost::numeric_cast<int64_t>(frameHeader.frameId));
        /*sqlite3_bind_int64(pStmt, 9, boost::lexical_cast<int64_t>(t_reserved));*/
        sqlite3_bind_int64(pStmt, 4, boost::numeric_cast<int64_t>(t_buf_size));
        sqlite3_bind_blob64(pStmt,5, (char*)t_pbuffer, t_buf_size, SQLITE_STATIC);

        // Call sqlite3_step() to run the virtual machine. Since the SQL being
        // executed is not a SELECT statement, we assume no data will be returned.
        // 
        rc = sqlite3_step(pStmt);
        COMMON_ASSERT(rc == SQLITE_DONE,true,"failed insert for frameid {0} camera id {1}",frameHeader.frameId,frameHeader.cameraId);
        if (rc==SQLITE_DONE) {
            row_id= sqlite3_last_insert_rowid(_pDB);
        }
        COMMON_ASSERT(row_id>0,true,"failed to get appropriate row_id");
        rc = sqlite3_finalize(pStmt);
        pStmt = nullptr;
        rc = sqlite3_prepare(
                                _pDB     // Database handle
                              , key_data_Sql     // SQL statement, UTF-8 encoded 
                              , -1       // Maximum length of zSql in bytes.
                              , &pStmt   // OUT: Statement handle
                              , 0        // OUT: Pointer to unused portion of zSql 
                            );
        COMMON_ASSERT(rc==SQLITE_OK,true,"failed to prepare sql statememnt {0}",key_data_Sql);
        /*
            "   id                 INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,"      // +
        "   data_id            INTEGER NOT NULL "
        "   frameID            INTEGER NOT NULL,"                                // + 
        "   cameraID           INTEGER NOT NULL,"                                // + 
        "   compressed_type    INTEGER NOT NULL,"                                // + 
        "   timestamp          INTEGER NOT NULL,"                                // + 
        "   time_ms            INTEGER NOT NULL,"                                // + 
        "   time_nanosec       INTEGER NOT NULL,"                                // +
        "   time_text          TEXT NOT NULL,   "                                // for DEBUG
        "   sync_info          INTEGER NOT NULL,"                                // +
        "   reserved           INTEGER"                                //

        */
        sqlite3_bind_int64(pStmt, 1, boost::numeric_cast<int64_t>(row_id));
        sqlite3_bind_int64(pStmt, 2, boost::numeric_cast<int64_t>(frameHeader.frameId));
        sqlite3_bind_int64(pStmt, 3, boost::numeric_cast<int64_t>(frameHeader.cameraId));
        sqlite3_bind_int64(pStmt, 4, boost::lexical_cast<int64_t>(this->_compressed_type));
        sqlite3_bind_int64(pStmt, 5, boost::numeric_cast<int64_t>(frameHeader.timestamp));
        sqlite3_bind_int64(pStmt, 6, boost::numeric_cast<int64_t>(ms_whole.count()));
        sqlite3_bind_int64(pStmt, 7, boost::numeric_cast<int64_t>(ms_fractional_as_ns.count()));
        sqlite3_bind_text (pStmt, 8, time_str.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int64(pStmt, 9, boost::numeric_cast<int64_t>(frameHeader.frameId));
        sqlite3_bind_int64(pStmt, 10, boost::numeric_cast<int64_t>(frameHeader.reserved_0));
        rc = sqlite3_step(pStmt);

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
    
}

}
}