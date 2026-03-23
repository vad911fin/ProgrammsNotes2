// --- DBWorker_RB_orig.cpp --
#include <libdataSender/DBWorker_RB.h>
#include <libcommon/libstorage_types.h>
#include <storage/sqlite_interop/load_configFile.h>      // for config.json


namespace tmk::dbpg
{

// --- init static vars ---
// DBWorker_RB DBWorker_RB::_Instance;


DBWorker_RB::DBWorker_RB(  const tmk::program_options::MODE_MIDDLE_BLOCKDB              mode,
                           const tmk::common::configuration::DBconnection_Config&       dbConfig,
                           tmk::storage::ring_buffer::RingBufferReader<unsigned char>&  rb_reader,
                           size_t                                                       maxNumObjects_inQueue,
                           Writer*                                                      writer
                        )
                        :  _rb_reader(rb_reader),
                           _mode(mode),                                                 // mode of work of programm
                           _maxNumObjects_inQueue(maxNumObjects_inQueue),
                           _obj_type(dbConfig.get_type_Object_inObservableType()),
                           _writer(writer),
                           _dbConfig(dbConfig)

{
    using tmk::storage::ObservableType;
    using tmk::storage::SimpleReader3Types_ThreadSafe;

    using tmk::common::Result_billet;
    using tmk::common::Result_mandrel;
    using tmk::common::Result_pipe;

    switch (_obj_type)
    {
        case ObservableType::BILLET:
        {
            _reader_billet.reset (new  SimpleReader3Types_ThreadSafe<Result_billet>(_obj_type,_rb_reader, _maxNumObjects_inQueue) );
            break;
        }
     
        case ObservableType::PIPE:
        {
            _reader_pipe.reset (new  SimpleReader3Types_ThreadSafe<Result_pipe>(_obj_type, _rb_reader, _maxNumObjects_inQueue) );
            break;
        }
        
        case ObservableType::MANDREL:
        {
            _reader_mandrel.reset (new  SimpleReader3Types_ThreadSafe<Result_mandrel>(_obj_type, _rb_reader, _maxNumObjects_inQueue) );
            break;
        }
    
        default:
        {
            COMMON_ASSERT(true,false,"%s unknown type %d",__PRETTY_FUNCTION__,_obj_type);
            break;
        }
    }


}


//     DBWorker_RB& DBWorker_RB::getInstance()
//     {
//         return _Instance;
//     }
//     
//     
//     DBWorker_RB& DBWorker_RB::Init(const tmk::program_options::MODE_MIDDLE_BLOCKDB                    mode,
//                                    const tmk::common::configuration::DBconnection_Config&             dbConfig,
//                                          tmk::storage::ring_buffer::RingBufferReader<unsigned char>&  rb_reader,
//                                          size_t                                                       maxNumObjects_inQueue,
//                                          Writer*                                                      writer)
//     {
//         using tmk::storage::ObservableType;
//         using tmk::storage::SimpleReader3Types_ThreadSafe;
//     
//         using tmk::common::Result_billet;
//         using tmk::common::Result_mandrel;
//         using tmk::common::Result_pipe;
//     
//         // _rb_reader             = rb_reader;
//         // _mode                  = mode;
//         // _maxNumObjects_inQueue = maxNumObjects_inQueue;
//         // _obj_type              = dbConfig.get_type_Object_inObservableType();
//         // _writer                = writer;
//         // _dbConfig              = dbConfig;
//         // 
//     //        switch (_obj_type)
//     //        {
//     //            case ObservableType::BILLET:
//     //            {
//     //                _reader_billet.reset (new  SimpleReader3Types_ThreadSafe<Result_billet>(_obj_type,_rb_reader, _maxNumObjects_inQueue) );
//     //                break;
//     //            }
//     //         
//     //            case ObservableType::PIPE:
//     //            {
//     //                _reader_pipe.reset (new  SimpleReader3Types_ThreadSafe<Result_pipe>(_obj_type, _rb_reader, _maxNumObjects_inQueue) );
//     //                break;
//     //            }
//     //            
//     //            case ObservableType::MANDREL:
//     //            {
//     //                _reader_mandrel.reset (new  SimpleReader3Types_ThreadSafe<Result_mandrel>(_obj_type, _rb_reader, _maxNumObjects_inQueue) );
//     //                break;
//     //            }
//     //        
//     //            default:
//     //            {
//     //                COMMON_ASSERT(true,false,"%s unknown type %d",__PRETTY_FUNCTION__,_obj_type);
//     //                break;
//     //            }
//     //        }
//     //    
//     //    
//     //    
//             return _Instance;
//     }



bool DBWorker_RB::get_dataDB( const tmk::storage::ObservableType  obj_type,
                              const std::string&                  connectionDB_string,
                              const std::string&                  selected_date,
                                    size_t&                       number_objects_on_date,
                                    size_t&                       max_id_for_selected_object_type,
                                    size_t&                       max_id_global) 
{
    // --- not implement ---
    return true;
}

void DBWorker_RB::get_init_dataDB( const std::string& selected_date,
                                         size_t&      number_objects_on_date,
                                         size_t&      max_id_for_selected_object_type,
                                         size_t&      max_id_global,
                                         size_t&      number_errors_objects_on_date,
                                         size_t&      max_id_from_table_errors_collection
                                 ) 
{
    if (_mode == tmk::program_options::MODE_MIDDLE_BLOCKDB::MODE_DB_RB )
    {
      //  // virtual bool get_dataDB( const tmk::storage::ObservableType  obj_type,
      //                              const std::string& connectionDB_string,
      //                              const std::string& selected_date,
      //                              size_t& number_objects_on_date,
      //                              size_t& max_id_for_selected_object_type,
      //                              size_t&  max_id_global);
        // _pinterfaceRemoteDatasender->get_dataDB()
        _writer->get_init_struct(selected_date, number_objects_on_date, max_id_for_selected_object_type, max_id_global, number_errors_objects_on_date, max_id_from_table_errors_collection);
    }
}



//void DBWorker_RB::Work(tmk::common::Result& result_object)
void DBWorker_RB::WorkWithObjectNonStatic(unsigned int toInMs)
{
    using tmk::storage::ObservableType;
    using tmk::storage::ObservableType::NOTYPE;
    using tmk::storage::ObservableType::PIPE_COOLED;
    using tmk::storage::ObservableType::PIPE;
    using tmk::storage::ObservableType::MANDREL;
    using tmk::storage::ObservableType::BILLET;
    
    CONSOLE( "\n");
    CONSOLE( "type (PIPE, MANDREL, BILLETS) of object is : %s", _dbConfig.get_type_Object() );
    ObservableType typeObject = _dbConfig.get_type_Object_inObservableType();

    switch (typeObject)
    {
        case PIPE:         {  work_pipe(toInMs);    break;}
        case MANDREL:      {  work_mandrel(toInMs); break;}
        case BILLET:       {  work_billet(toInMs);  break;}
        case NOTYPE:       {  COMMON_ASSERT(false, true, "config section DBconnection_Config in file config.json hold wrong type: NOTYPE");      break;}
        case PIPE_COOLED:  {  COMMON_ASSERT(false, true, "config section DBconnection_Config in file config.json hold wrong type: PIPE_COOLED"); break;}
        default:           {  COMMON_ASSERT(false, true, "config section DBconnection_Config in file config.json hold wrong unknown type");      break;}
    }

} // end func void WorkWithObject ()

DBWorker_RB::~DBWorker_RB()
{
}

void DBWorker_RB::set_mode(const tmk::program_options::MODE_MIDDLE_BLOCKDB t_mode)
{
    _mode = t_mode;
} 

tmk::program_options::MODE_MIDDLE_BLOCKDB  DBWorker_RB::get_mode() const
{
    return _mode;
}


void DBWorker_RB::work_billet(unsigned int time_duration_ms)
{
    using tmk::common::Result_billet;

    Result_billet obj_result_billet;
    bool is_read_complete = false;

    obj_result_billet = _reader_billet->read(is_read_complete, time_duration_ms);
    if (is_read_complete)
    {
        _writer->write( obj_result_billet);
    }
}


void DBWorker_RB::work_pipe(unsigned int time_duration_ms)
{
    using tmk::common::Result_pipe;

    Result_pipe obj_result_pipe;
    bool is_read_complete = false;

    obj_result_pipe = _reader_pipe->read(is_read_complete, time_duration_ms);
    if (is_read_complete)
    {
        _writer->write(obj_result_pipe);
    }
}


void DBWorker_RB::work_mandrel(unsigned int time_duration_ms)
{
    using tmk::common::Result_mandrel;

    Result_mandrel obj_result_mandrel;
    bool is_read_complete = false;

    obj_result_mandrel = _reader_mandrel->read(is_read_complete, time_duration_ms);
    if (is_read_complete)
    {
        _writer->write(obj_result_mandrel);
    }
}


void DBWorker_RB::set_init_struct(data_InitStateDB& dataDB)
{
    WriterWinnum_abstract* localWriter = nullptr;
    try
    {
        localWriter = dynamic_cast<WriterWinnum_abstract*>(_writer);
    }
    catch(const std::bad_cast& err)
    {
        TRACE_N_CONSOLE(ERROR, "[DBWorker_RB]: i can't make dynamic_cast for _writer and make pointer to  WriterWinnum_abstract*, looks this writer have parent like WriterDB_abstract but not WriterWinnum_abstract, error: %s", err.what());
        throw;
    }
    if (localWriter)
    {
        localWriter->set_init_struct(dataDB);
    }
}



//    void DBWorker_RB::set_IRemoteDatasender(tmk::remoting::IRemoteDatasender* pIFace)
//    {
//        _pinterfaceRemoteDatasender.reset(pIFace);
//    }
//    
//    
//    std::unique_ptr<tmk::remoting::IRemoteDatasender>&  DBWorker_RB::get_IRemoteDatasender()
//    {
//         return _pinterfaceRemoteDatasender;
//    }



} // end namespace tmk::dbpg


