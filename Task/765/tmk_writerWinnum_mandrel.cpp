#include <dbpg/tmk_writerWinnum_mandrel.h>
#include <dbpg/tmkexception.h>
#include <dbpg/tmk_writerWinnum_XcommonFunctions.h>
#include <log/trace.h>                          // for show info on monitor use CONSOLE()
#include <dbpg/aux_dbpg.h>

#include <boost/lexical_cast.hpp>
#include <curl/curl.h>                          // include lib CURL 

namespace ts = tmk::storage;
namespace td = tmk::dbpg;


using tmk::common::Result;

using tmk::common::Result_base;
using tmk::common::Result_billet;
using tmk::common::Result_Defect;
using tmk::common::Result_mandrel;
using tmk::common::Result_pipe;


namespace tmk::dbpg
{

using tmk::common::Result;

using tmk::common::Result_base;
using tmk::common::Result_billet;
using tmk::common::Result_Defect;
using tmk::common::Result_mandrel;
using tmk::common::Result_pipe;

//    WriterWinnum_mandrel::WriterWinnum_mandrel()
//    {
//          //   CONSOLE("constructor WriterWinnum_mandrel()");
//    }

WriterWinnum_mandrel::WriterWinnum_mandrel(const tmk::common::configuration::WinnumConnection_Config & winnumConfig)
        : _winnumConfig(winnumConfig)
{
}

WriterWinnum_mandrel::~WriterWinnum_mandrel()
{    //   CONSOLE("destructor ~WriterWinnum_mandrel()");
}


// write in Winnum, return 0 - OK, false - error in process 
int  WriterWinnum_mandrel::writeToWinnum(       Connection_toDB&                     connection_toDB,
                                          const ts::ObjectRef<ts::FrameData>&        framedata_ref,
                                          const ts::ObjectRef<ts::Frame>&            frame_ref,
                                          const ts::ObjectRef<ts::ObjectDescriptor>& Object_ref)
{
    int result = static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_OK);
    std::string func_name = "int td::WriterWinnum_mandrel::writeToWinnum( tmk::ns_connection_toDB::Connection_toDB&, const ts::ObjectRef<ts::FrameData>& , const ts::ObjectRef<ts::Frame>&, const ts::ObjectRef<ts::ObjectDescriptor>& )";
    try
    {
        // --- set time of event ---
        std::string myDate    = tmk::dbpg::AUX_DBPG::getDateString(framedata_ref.getPTR()->get_last_detection());
        std::string myTimeMS  = tmk::dbpg::AUX_DBPG::getTimeWithMSString(framedata_ref.getPTR()->get_last_detection());
        std::string str_space = "%20";
        std::string str_last_detection  = myDate + str_space + myTimeMS;
        std::string event_time = str_last_detection;

        DateForWinnum dateWinnum(event_time);
        CONSOLE("We work in writerWinnum for mandrel");
        // --- type of signal --- 
        std::map < std::string, std::string > map_signalMapper_mandrel =  {
                                                                            {"system_CVS",                "CVS"        },  // -- add as header
                                                                            {"object_id",                 "CVS.D1"     },
                                                                            {"num_record_froms_dayStart", "CVS.D1.1"   },
                                                                            {"number",                    "CVS.D1.2"   },
                                                                            {"last_detection",            "CVS.D1.3"   },
                                                                            {"condition",                 "CVS.D1.4"   },
                                                                            {"defect_TotalNumbers",       "CVS.D1.5"   },
                                                                         //   {"diameter",                  "CVS.D1.6"   },
                                                                            {"defect_number",             "CVS.D1.5.1" },
                                                                            {"mandrel_number",            "CVS.D1.5.2" },    //-- i hadn't such parameter, i'm  use "number" CVS.D1.2
                                                                            {"defect_last_detection",     "CVS.D1.5.3" },
                                                                         // {"dimention",                 "CVS.D1.5.4" },    // ???  -- i hadn't such parameter, i have only defect_size 
                                                                            {"defect_length",             "CVS.D1.5.4" },    //   -- i hadn't such parameter, i have only defect_size 
                                                                            {"defect_width",              "CVS.D1.5.5" },    //   -- i hadn't such parameter, i have only defect_size 
                                                                            {"defect_depth",              "CVS.D1.5.6" },
                                                                            {"defect_position",           "CVS.D1.5.7" },
                                                                            {"defect_url",                "CVS.D1.5.8" },
                                                                            {"defect_condition",          "CVS.D1.5.9" },    // --- i hadn't such parameter
                                                                            {"defect_name",               "CVS.D1.5.10"},    // --- i hadn't such parameter, it's only in DB
                                                                            {"defect_template",           "CVS.D1.5.11"},    // --- i hadn't such parameter
                                                                            {"defect_criticalLevel",      "CVS.D1.CR"  },    // i haven't this value
                                                                            {"systemMandrel_error",       "CVS.D1.ERR" }     // i haven't this value, will compile
                                                                          };
        //------- object_id --- CVS.D1 -------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("object_id");  // str_object_id 
        dateWinnum.str_value = boost::lexical_cast<std::string>(Object_ref.getPTR()->_id._id);
        dateWinnum.str_type  = "LONG";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- object_id_from_start_day --- CVS.D1.1 ------- time from the start of the day - i still have not all date
        unsigned short num_record_froms_dayStart = 0;                                          // uint16_t !!! ??? we should get it from DB
        dateWinnum.str_id    = map_signalMapper_mandrel.at("num_record_froms_dayStart");       // str_num_record_froms_dayStart
        dateWinnum.str_value = boost::lexical_cast<std::string>(num_record_froms_dayStart);;
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        //------- number --- CVS.D1.2 ---------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("number");              // str_number
        dateWinnum.str_value = framedata_ref.getPTR()->get_number();
    
        // check what number is absent
        if (dateWinnum.str_value.size() == 0)
        {
          dateWinnum.str_value ="0";
        }
        dateWinnum.str_type = "CHAR";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        //------- last_detection --- CVS.D1.3 ---------
        dateWinnum.str_id     = map_signalMapper_mandrel.at("last_detection");      // str_last_detection
        dateWinnum.str_value  = str_last_detection;
        dateWinnum.str_type  = "DATETIME";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- condition --- CVS.D1.4 --------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("condition");               // str_condition
        size_t numbers_defects = framedata_ref.getPTR()->get_vec_Defect().size();
        dateWinnum.str_value = (numbers_defects > 0)? "0": "1";                        // condition of mandrel, 0 - we have defects, 1 - we haven't defects
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        //------- defect_numbers- is a number of defects --- CVS.D1.5 -----------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_TotalNumbers");     // str_defect_TotalNumbers
        dateWinnum.str_value = boost::lexical_cast<std::string>(numbers_defects);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        //------------------------------------------------------------------------
        // ---- now will process all Defects in vec ------------------------------
        //------------------------------------------------------------------------
        size_t num_defect = 0;
        for (size_t i = 0; i < numbers_defects; ++i )
        {
            //------- number of defect  - CVS.D1.5.1 -----------
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_number");     // str_defect_number  -- possiable it's mean number of type defects
            auto defect_id       = framedata_ref.getPTR()->get_vec_Defect()[i].get_defect_id();
            dateWinnum.str_value = boost::lexical_cast<std::string>((defect_id));
            dateWinnum.str_type  = "INT";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            //------- mandrel_number  - CVS.D1.5.2 -----------
            dateWinnum.str_id    = map_signalMapper_mandrel.at("mandrel_number");         // str_number
            dateWinnum.str_value = framedata_ref.getPTR()->get_number();
            // check what number is absent
            if (dateWinnum.str_value.size() == 0)
            {
             dateWinnum.str_value ="0";
            }
            dateWinnum.str_type = "CHAR";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ------- defect_time of detection of the defect  -- CVS.D1.5.3 -----
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_last_detection");              // str_time_detection_defect
            std::string defect_myDate    = tmk::dbpg::AUX_DBPG::getDateString(framedata_ref.getPTR()->get_vec_Defect()[i].get_last_detection());
            std::string defect_myTimeMS  = tmk::dbpg::AUX_DBPG::getTimeWithMSString(framedata_ref.getPTR()->get_vec_Defect()[i].get_last_detection());
            std::string str_defect_last_detection  = defect_myDate + "%20" + defect_myTimeMS;
            dateWinnum.str_value  = str_defect_last_detection;
            dateWinnum.str_type  = "DATETIME";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ----defect_length CVS.D1.5.4 ----
            // !!! length is absent, we have only size of defect 
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_length");              // str_defect_length
            unsigned short defect_length = 0;
            dateWinnum.str_value = boost::lexical_cast<std::string>(defect_length);
            dateWinnum.str_type  = "INT";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ----defect_width  CVS.D1.5.5 ---- 
            // width we will count it like size, we have only size of defect
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_width");              // str_defect_size
            double v_width = framedata_ref.getPTR()->get_vec_Defect()[i].get_size();
            unsigned short defect_width = boost::numeric_cast<unsigned short>(v_width);
            dateWinnum.str_value = boost::lexical_cast<std::string>(defect_width);
            dateWinnum.str_type  = "INT";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ----defect_depth  CVS.D1.5.6 ---- 
            // depth 
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_depth");              // str_defect_depth
            double v_depth = framedata_ref.getPTR()->get_vec_Defect()[i].get_depth();
            unsigned short defect_depth = boost::numeric_cast<unsigned short>(v_depth);
            dateWinnum.str_value = boost::lexical_cast<std::string>(defect_depth);
            dateWinnum.str_type  = "INT";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ----defect_position  CVS.D1.5.7 ---- 
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_position");              // str_defect_position
            double v_defect_position = framedata_ref.getPTR()->get_vec_Defect()[i].get_position();
            unsigned short defect_position  = boost::numeric_cast<unsigned short>(v_defect_position);
            dateWinnum.str_value = boost::lexical_cast<std::string>(defect_position);
            dateWinnum.str_type  = "INT";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ---- defect_name, the url where is images, CVS.D1.5.10 ---- 
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_name");              // str_defect_name
            int v_defect_name = framedata_ref.getPTR()->get_vec_Defect()[i].get_defect_id();
            std::string  defect_name = boost::lexical_cast<std::string>(v_defect_name);
            dateWinnum.str_value = dateWinnum.map_mandrels_defects_name.at(defect_name);
            dateWinnum.str_type  = "CHAR";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ---- defect_preview, the url where is images, CVS.D1.5.8 ---- 
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_url");              // str_defect_url
            dateWinnum.str_value = framedata_ref.getPTR()->get_vec_Defect()[i].get_image_url();
            dateWinnum.str_type  = "CHAR";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // ---- defect_template, the url where is images, CVS.D1.5.11 ---- 
            // template_url we should to get from DB, but we can get it from own local Data storage
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_template");                  // str_defect_url
            dateWinnum.str_value = dateWinnum.map_template_url.at("template_url_mandrel");          // we get from const struct 
            dateWinnum.str_type  = "CHAR";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
            // --- critical defect condition CVS.D1.5.9, we still haven't such condition, but we will use our condition 
            dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_condition");              // str_defect_condition, we haven't defect_condition, so i use only condition
            dateWinnum.str_value = (framedata_ref.getPTR()->get_condition())? "1": "0"; 
            dateWinnum.str_type  = "BIT";
            make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        }  // for each i_defect from numbers_defects
        //------- diameter --- CVS.D1.6 --------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("diameter");                                  // str_diameter 
        dateWinnum.str_value = boost::lexical_cast<std::string>(framedata_ref.getPTR()->get_diameter());
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        //------- defect_criticalLevel --- CVS.D1.CR --------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_criticalLevel");             // str_defect_criticalLevel we haven't such parameter, but can print condition as this parameter
        dateWinnum.str_value = (framedata_ref.getPTR()->get_condition())? "0": "1";             // 0 - all Ok, no critical defects; 1 - we get some bad defects
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        // --- "systemMandrel_error",  -------------- "CVS.D1.ERR"
        dateWinnum.str_id    = map_signalMapper_mandrel.at("systemMandrel_error");             // general system_error, we haven't now such sign
        dateWinnum.str_value = (framedata_ref.getPTR()->get_condition())? "1": "0";            // 0 - no Errors, 1 - we have Error ???? condition TRUE  or False we will use in good mode? 
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_nonRegularTypeSignal);
        //-----------------------------
        // we fill DateForWinnum
        std::string str_winnum_url = connection_toDB.get_jsonInfoBlocks().winnumConfig.get_partConnectionString();
        
        CONSOLE("Winnum_URL           : %s", str_winnum_url    );                        // url to winnum
        CONSOLE("all data was show");                                                    // we made flush for string

        // ---- Way2 async sending data  [1]
        // --- Send packeges ---
        // int num_packages = dateWinnum.vec_id.size();  // how many packeges we will send
        //for (int i= 0; i < num_packages; ++i) {
        // setting CURL protocol
        // We'll use GET method of REST API, POST method hide in code, you don't POST request see in browser, but GET you see : name=andrew&age=45 and ect..
        // create pointer on CURL object
        int num_packages = dateWinnum.vec_id.size();               // how many packeges we will send
        std::vector<CURL*> vec_curl (num_packages, NULL);          // container for CURL* curl
        CURLM* multi_handle;                                       // holds  multi_handles  curlm
        CURLcode res;                                              // this variable for result of request to other server
        CURLMcode mc;                                              // mc - how many packages still need to be sending
        std::vector<std::string>vec_responseString;                                      
        multi_handle = curl_multi_init( );   // initialization multi_handle curl
        for (int i = 0; i < num_packages; ++i)
        {
            // init and start new session, func return object CURL or NULL if happend some error
            vec_curl.at(i)=curl_easy_init();
            // check what we can work with lib CURL, if all ok
            if(vec_curl.at(i) != NULL) 
            {
                std::string result_data_string = buildWinnumString_byOneValue(dateWinnum, i, str_winnum_url);
                CONSOLE("package for Winnum: %s", result_data_string);
                // First set the URL that is about to receive our GET
                curl_easy_setopt(vec_curl.at(i), CURLOPT_URL, result_data_string.c_str());
                // pointed func for save the answer from other computer
                curl_multi_add_handle(multi_handle, vec_curl.at(i));
            }
            // something wrong
            else
            {
              CONSOLE("CURL not initialized! in func: %s", func_name);
              throw (TMKEXCEPTION(func_name, "ERROR_LIBCURL_NOT_INITIALIZED"  )); // ERROR_LIBCURL_NOT_INITIALIZED
              return static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_SOMETHING_BAD);
            }
        }  // end for (int i = 0; i < num_packages; ++i)

        // now send all packages
        int still_running;
        do
        {
            mc = curl_multi_perform(multi_handle, &still_running);
            if(!mc && still_running)
            {
                mc = curl_multi_poll(multi_handle, NULL, 0, 1000, NULL);
            }
            // check result of performed
            if (mc)
            {
                CONSOLE("curl_multy_poll() failed, code: %d", (static_cast<int>(mc)));
            }
            // if there are still transfers, loop!
        } while (still_running);

        // --- remove all easy handles 
        // always cleanup 
        for (int i = 0; i < num_packages; ++i)
        {
            curl_easy_cleanup(vec_curl.at(i));
        }
        // --- close down a multi session 
        curl_multi_cleanup(multi_handle);
    }
    // ---- Way2 async sending data  [2]
    catch(TMKEXCEPTION& err)
    {
        TRACE_N_CONSOLE(ERROR, " something bad in func: %s,  error: %s", __PRETTY_FUNCTION__,  err.what());
        throw;
    }
    catch(...)
    {
        TRACE_N_CONSOLE(ERROR, "Something bad in func: %s", func_name);
        throw;
    }

    return result;
}  // end func writeToWinnum()


int WriterWinnum_mandrel::write(tmk::common::Result& object_res )
{
    TRACE_N_CONSOLE(WARNING,"WriterWinnum_mandrel::writeToWinnum( tmk::ns_connection_toDB::Connection_toDB&, tmk::common::Result& ) - not implementet yet");
    return 0;
}



int WriterWinnum_mandrel::write(Result_base& ref_object_res) 
{
    int result = static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_OK);
    std::string func_name = "int td::WriterWinnum_mandrel::writeToWinnum( tmk::ns_connection_toDB::Connection_toDB&, const ts::ObjectRef<ts::FrameData>& , const ts::ObjectRef<ts::Frame>&, const ts::ObjectRef<ts::ObjectDescriptor>& )";

    

try{

    Result_mandrel&  object_res = static_cast<Result_mandrel&>(ref_object_res);

    std::string event_time = object_res.get_time_forWinnum();
    DateForWinnum dateWinnum(event_time);



    CONSOLE("We work in writerWinnum for mandrel"); 
    // --- type of signal --- 
    
    //list of signals:  CVS.D1, CVS.D1.1, CVS.D1.2, CVS.D1.3, CVS.D1.4, CVS.D1.5,  CVS.D1.5.1, CVS.D1.5.2, CVS.D1.5.3, CVS.D1.5.4, CVS.D1.5.5, CVS.D1.5.6, CVS.D1.5.7, CVS.D1.5.8, CVS.D1.5.9, CVS.D1.5.10, CVS.D1.5.11, CVS.D1.6, CVS.D1.CR, CVS.D1.ERR
    std::map < std::string, std::string > map_signalMapper_mandrel =  {
                                                                            {"system_CVS",                "CVS"        },  // -- add as header
                                                                            {"object_id",                 "CVS.D1"     },
                                                                            {"num_record_froms_dayStart", "CVS.D1.1"   },
                                                                            {"number",                    "CVS.D1.2"   },
                                                                            {"last_detection",            "CVS.D1.3"   },
                                                                            {"condition",                 "CVS.D1.4"   },
                                                                            {"defect_TotalNumbers",       "CVS.D1.5"   },
                                                                            {"defect_number",             "CVS.D1.5.1" },
                                                                            {"mandrel_number",            "CVS.D1.5.2" },    //-- i hadn't such parameter, i'm  use "number" CVS.D1.2
                                                                            {"defect_last_detection",     "CVS.D1.5.3" },
                                                                            {"defect_length",             "CVS.D1.5.4" },    //   -- i hadn't such parameter, i have only defect_size 
                                                                            {"defect_width",              "CVS.D1.5.5" },    //   -- i hadn't such parameter, i have only defect_size 
                                                                            {"defect_depth",              "CVS.D1.5.6" },
                                                                            {"defect_position",           "CVS.D1.5.7" },
                                                                            {"defect_url",                "CVS.D1.5.8" },
                                                                            {"defect_condition",          "CVS.D1.5.9" },    // --- i hadn't such parameter,take  it from DB or calculate
                                                                            {"defect_area",               "CVS.D1.5.10"},    // defect_area = defect_length * defect_width
                                                                         // {"defect_template",           "CVS.D1.5.11"},    // not in table !!! delete it--- i hadn't such parameter
                                                                            {"defect_criticalLevel",      "CVS.D1.CR"  },    // i haven't this value
                                                                            {"systemMandrel_error",       "CVS.D1.ERR" }     // i haven't this value, will compile
                                                                        };
      
    //------- object_id --- CVS.D1      // TODO !-------
    // dateWinnum.str_id    = map_signalMapper_mandrel.at("object_id");  // str_object_id 
    // dateWinnum.str_value = boost::lexical_cast<std::string>(Object_ref.getPTR()->_id._id);
    // dateWinnum.str_type  = "LONG";
    // make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

    //------- object_id_from_start_day // TODO !--- CVS.D1.1 ------- time from the start of the day - i still have not all date
    unsigned short num_record_froms_dayStart = 0;                                          // uint16_t !!! ??? we should get it from DB
    dateWinnum.str_id    = map_signalMapper_mandrel.at("num_record_froms_dayStart");       // str_num_record_froms_dayStart
    dateWinnum.str_value = boost::lexical_cast<std::string>(num_record_froms_dayStart);;
    dateWinnum.str_type  = "INT";
    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

    //------- number --- CVS.D1.2 ---------
    dateWinnum.str_id    = map_signalMapper_mandrel.at("number");              // str_number
    dateWinnum.str_value = object_res.get_number();
    // check what number is absent
    if (dateWinnum.str_value.size() == 0) 
    {
        dateWinnum.str_value ="0";
    }
    dateWinnum.str_type = "CHAR";
    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

    //------- last_detection --- CVS.D1.3 ---------
    dateWinnum.str_id     = map_signalMapper_mandrel.at("last_detection");      // str_last_detection
    // std::string myDate    = tmk::service_func::getDateString(framedata_ref.getPTR()->get_last_detection());
    // std::string myTimeMS  = tmk::service_func::getTimeWithMSString(framedata_ref.getPTR()->get_last_detection());
    // std::string myTime = tmk::service_func::getTimeString(framedata_ref.getPTR()->get_last_detection());
    // std::string str_last_detection  = myDate + "T" + myTimeMS;
    // dateWinnum.str_value  = str_last_detection;
    dateWinnum.str_value  = object_res.get_time_forWinnum();
    dateWinnum.str_type  = "DATETIME";
    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);          // --- !!!! map_regularTypeSignal use here only this type, at least at this point "last_detection"

    //------- condition --- CVS.D1.4 --------
    dateWinnum.str_id    = map_signalMapper_mandrel.at("condition");               // str_condition
    size_t numbers_defects = object_res.get_vec_Defects().size();
    dateWinnum.str_value = (numbers_defects > 0)? "0": "1";                        // condition of mandrel, 0 - we have defects, 1 - we haven't defects
    dateWinnum.str_type  = "BIT";
    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

    //------- defect_numbers- is a number of defects --- CVS.D1.5 -----------
    dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_TotalNumbers");     // str_defect_TotalNumbers
    dateWinnum.str_value = boost::lexical_cast<std::string>(numbers_defects);
    dateWinnum.str_type  = "INT";
    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

    //------------------------------------------------------------------------
    // ---- now will process all Defects in vec ------------------------------
    //------------------------------------------------------------------------
    size_t num_defect = 0;
    for (size_t i = 0; i < numbers_defects; ++i ) 
    {

        //------- number of defect  - CVS.D1.5.1 -----------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_number");     // str_defect_number  -- possiable it's mean number of type defects
        auto defect_id       = object_res.get_vec_Defects()[i].get_defect_id();
        dateWinnum.str_value = boost::lexical_cast<std::string>((defect_id));
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        //------- mandrel_number  - CVS.D1.5.2 -----------
        dateWinnum.str_id    = map_signalMapper_mandrel.at("mandrel_number");         // str_number
        dateWinnum.str_value = object_res.get_number();
        // check what number is absent
        if (dateWinnum.str_value.size() == 0) 
        {
            dateWinnum.str_value ="0";
        }
        dateWinnum.str_type = "CHAR";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);


        // ------- defect_time of detection of the defect  -- CVS.D1.5.3 -----
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_last_detection");              // str_time_detection_defect
        // std::string defect_myDate    = tmk::service_func::getDateString(framedata_ref.getPTR()->get_vec_Defect()[i].get_last_detection());
        // std::string defect_myTimeMS  = tmk::service_func::getTimeWithMSString(framedata_ref.getPTR()->get_vec_Defect()[i].get_last_detection());
        // std::string str_defect_last_detection  = defect_myDate + "T" + defect_myTimeMS;
        // dateWinnum.str_value = str_defect_last_detection;
        dateWinnum.str_value = object_res.get_vec_Defects()[i].get_last_detection();
        // tmk::TimeT defect_last_detection =  framedata_ref.getPTR()->get_vec_Defect()[i].get_last_detection();
        // dateWinnum.str_value = tmk::service_func::getFullTimeString2(defect_last_detection);
        dateWinnum.str_type  = "DATETIME";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);


        // ----defect_length CVS.D1.5.4 ----
        // !!! length is absent, we have only size of defect 
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_length");              // str_defect_length
        // double v_length = framedata_ref.getPTR()->get_vec_Defect()[i].get_length();
        // unsigned short defect_length = boost::numeric_cast<unsigned short>(v_length);
        // unsigned short defect_length = object_res.get_vec_Defects()[i].get_defect_length();
        unsigned short defect_length = object_res.get_vec_Defects()[i].get_defect_length();  // get_defect_length()
        dateWinnum.str_value = boost::lexical_cast<std::string>(defect_length);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        // ----defect_width  CVS.D1.5.5 ---- 
        // width we will count it like size, we have only size of defect
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_width");              // str_defect_size
        double v_width = object_res.get_vec_Defects()[i].get_defect_width();
        unsigned short defect_width = boost::numeric_cast<unsigned short>(v_width);
        dateWinnum.str_value = boost::lexical_cast<std::string>(defect_width);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        // ----defect_depth  CVS.D1.5.6 ---- 
        // depth 
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_depth");              // str_defect_depth
        double v_depth = object_res.get_vec_Defects()[i].get_defect_depth();
        unsigned short defect_depth = boost::numeric_cast<unsigned short>(v_depth);
        dateWinnum.str_value = boost::lexical_cast<std::string>(defect_depth);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);


        // ----defect_position  CVS.D1.5.7 ---- 
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_position");          // str_defect_position
        double v_defect_position = object_res.get_vec_Defects()[i].get_position();
        unsigned short defect_position  = boost::numeric_cast<unsigned short>(v_defect_position);
        dateWinnum.str_value = boost::lexical_cast<std::string>(defect_position);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        // ---- defect_name, the url where is images, CVS.D1.5.10 ---- 
        //    dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_name");             // str_defect_name
        //    int v_defect_name = object_res.get_vec_Defects()[i].get_defect_id();
        //    std::string  defect_name = boost::lexical_cast<std::string>(v_defect_name);
        //    dateWinnum.str_value = dateWinnum.map_mandrels_defects_name.at(defect_name);
        //    dateWinnum.str_type  = "CHAR";
        //    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        // ---- defect_name, the url where is images, CVS.D1.5.10 ---- 
           dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_area");             // str_defect_name
           // int v_defect_area = object_res.get_vec_Defects()[i].get_defect_length() * object_res.get_vec_Defects()[i].get_defect_width()
           unsigned short v_defect_area = defect_length * defect_width;
           dateWinnum.str_value = boost::lexical_cast<std::string>(v_defect_area);
           dateWinnum.str_type  = "CHAR";
           make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        // ---- defect_preview, the url where is images, CVS.D1.5.8 ---- 
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_url");              // str_defect_url
        dateWinnum.str_value = object_res.get_vec_Defects()[i].get_image_url();
        dateWinnum.str_type  = "CHAR";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);


        //    // ---- defect_template, the url where is images, CVS.D1.5.11 ---- not use !
        //    // template_url we should to get from DB, but we can get it from own local Data storage
        //    dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_template");                  // str_defect_url
        //    dateWinnum.str_value = dateWinnum.map_template_url.at("template_url_mandrel");          // we get from const struct 
        //    dateWinnum.str_type  = "CHAR";
        //    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);


        // --- critical defect condition CVS.D1.5.9, we still haven't such condition, but we will use our condition 
        dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_condition");                 // str_defect_condition, we haven't defect_condition, so i use only condition
        dateWinnum.str_value = (object_res.get_condition())? "1": "0"; 
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);


    }  // for each i_defect from numbers_defects

    //    //------- diameter --- CVS.D1.6 -------- not use !
    //    dateWinnum.str_id    = map_signalMapper_mandrel.at("diameter");                                  // str_diameter 
    //    dateWinnum.str_value = boost::lexical_cast<std::string>(object_res.get_diameter());
    //    dateWinnum.str_type  = "INT";
    //    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);


    //------- defect_criticalLevel --- CVS.D1.CR --------
    dateWinnum.str_id    = map_signalMapper_mandrel.at("defect_criticalLevel");             // str_defect_criticalLevel we haven't such parameter, but can print this condition as this parameter
    dateWinnum.str_value = (object_res.get_condition())? "0": "1";                          // 0 - all Ok, no critical defects; 1 - we get some bad defects
    dateWinnum.str_type  = "BIT";
    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

    // --- "systemMandrel_error",  -------------- "CVS.D1.ERR"
    dateWinnum.str_id    = map_signalMapper_mandrel.at("systemMandrel_error");             // general system_error, we haven't now such sign
    dateWinnum.str_value = (object_res.get_condition())? "1": "0";                         // 0 - no Errors, 1 - we have Error ???? condition TRUE  or False we will use in good mode? 
    dateWinnum.str_type  = "BIT";
    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
    //-----------------------------

    
    // we fill DateForWinnum

    // std::string str_winnum_url = connection_toDB.get_jsonInfoBlocks().winnumConfig.get_partConnectionString();
    std::string str_winnum_url = _winnumConfig.get_partConnectionString();

    //std::string result_data_string = str_winnum_url + makeHeader_CVS() + buildDataWinnumString(dateWinnum);

    // std::string test_data_string =  "https://vivazzi.pro/test-request/?par_1=foo&par_2=bar";
    // std::string test_data_string =  "https://vivazzi.pro";

    CONSOLE("Winnum_URL:  %s", str_winnum_url); 
    // CONSOLE("WinnumConectionString: %s", result_data_string);              // Debug string
    CONSOLE("all data was show");                                             // we made flush for string ??? 
    // CONSOLE("Test string for check GET: %s", test_data_string);            // Debug test string // res should return: OK,GET,query_string par_1=foo&par_2=bar





    //      // ---- Way sync sending data  [1] -- this work
    //      // --- Send packeges ---
    //      // int num_packages = dateWinnum.vec_id.size();  // how many packeges we will send
    //      //for (int i= 0; i < num_packages; ++i)
    //      {
    //   
    //          // setting CURL protocol
    //          // We'll use GET method of REST API, POST method hide in code, you don't POST request see in browser, but GET you see : name=andrew&age=45 and ect..
    //          // create pointer on CURL object
    //          CURL* curl;
    //          CURLcode res; // this variable for result of request to other server
    //          
    //      
    //      
    //          // init and start new session, func return object CURL or NULL if happend some error
    //          curl=curl_easy_init();
    //  
    //  
    //      
    //      
    //          // check what we can work with lib CURL
    //          // if all ok
    //          if(curl != NULL)
    //          {
    //      
    //              // --- Send packeges ---
    //              int num_packages = dateWinnum.vec_id.size();  // how many packeges we will send
    //              for (int i= 0; i < num_packages; ++i) 
    //              {
    //      
    //              std::string result_data_string = buildWinnumString_byOneValue(dateWinnum, i, str_winnum_url);
    //              CONSOLE("package for Winnum: %s", result_data_string);
    //      
    //              // First set the URL that is about to receive our GET
    //              curl_easy_setopt(curl, CURLOPT_URL, result_data_string.c_str());
    //              // pointed func for save the answer from other computer
    //              std::string responseString;                                      
    //              curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
    //              curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseString);
    //      
    //      
    //              // Perform the request, res will get the return code 
    //              res = curl_easy_perform(curl);                       
    //      
    //              // Check for errors 
    //              if(res != CURLE_OK)
    //              {
    //                  TRACE_N_CONSOLE(WARNING, "curl_easy_perform() failed: %s", curl_easy_strerror(res)");
    //              }
    //  
    //              CONSOLE("curl get response after operation : %s", responseString);
    //          }
    //          // always cleanup 
    //          curl_easy_cleanup(curl);
    //  
    //      }
    //  
    //        // something wrong
    //        else
    //        {
    //          TRACE_N_CONSOLE(WARNING, "CURL not initialized! in func: %s", __PRETTY_FUNCTION__);
    //          throw (TMKEXCEPTION(func_name, "ERROR_LIBCURL_NOT_INITIALIZED"  )); // ERROR_LIBCURL_NOT_INITIALIZED
    //          return static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_SOMETHING_BAD);
    //        }
    //      
    //       curl_global_cleanup();
    //      
    //     }
    //     // ---- Way sync sending data  [2]




    // ---- Way2 async sending data  [1]
    // --- Send packeges ---
    // int num_packages = dateWinnum.vec_id.size();  // how many packeges we will send
    //for (int i= 0; i < num_packages; ++i) {
   
    // setting CURL protocol
    // We'll use GET method of REST API, POST method hide in code, you don't POST request see in browser, but GET you see : name=andrew&age=45 and ect..
    // create pointer on CURL object
    int num_packages = dateWinnum.vec_id.size();               // how many packeges we will send
    std::vector<CURL*> vec_curl (num_packages, NULL);          // container for CURL* curl
    CURLM* multi_handle;                                       // holds  multi_handles  curlm
    CURLcode res;                                              // this variable for result of request to other server
    CURLMcode mc;                                              // mc - how many packages still need to be sending
    std::vector<std::string>vec_responseString;                                      

    multi_handle = curl_multi_init( );   // initialization multi_handle curl

    for (int i = 0; i < num_packages; ++i)
    {
        // init and start new session, func return object CURL or NULL if happend some error
        vec_curl.at(i)=curl_easy_init();
        // check what we can work with lib CURL, if all ok
        if(vec_curl.at(i) != NULL) 
        {
            std::string result_data_string = buildWinnumString_byOneValue(dateWinnum, i, str_winnum_url);
            CONSOLE("package for Winnum: %s", result_data_string);
            // First set the URL that is about to receive our GET
            curl_easy_setopt(vec_curl.at(i), CURLOPT_URL, result_data_string.c_str());
            // pointed func for save the answer from other computer
            //  curl_easy_setopt(vec_curl.at(i), CURLOPT_WRITEFUNCTION, write_data);            // point function     - 'write_data' which recived data from remote comp
            //  curl_easy_setopt(vec_curl.at(i), CURLOPT_WRITEDATA, &vec_responseString.at(i)); // vec_responseString -  hold answer from remote comp
            curl_multi_add_handle(multi_handle, vec_curl.at(i));
        }
        // something wrong
        else
        {
            TRACE_N_CONSOLE(WARNING," [WriterWinnum_mandrel] CURL not initialized! in func: %s", __PRETTY_FUNCTION__);
            throw (TMKEXCEPTION(func_name, "ERROR_LIBCURL_NOT_INITIALIZED"  )); // ERROR_LIBCURL_NOT_INITIALIZED
            return static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_SOMETHING_BAD);
        }
    }  // end for (int i = 0; i < num_packages; ++i)
  
    // now send all packages
    int still_running;
    do {
            mc = curl_multi_perform(multi_handle, &still_running);
    
    
            //    // ----- check what happens with packages [1]-----
            //    struct CURLMsg *m;
            //    do {
            //        int msgq = 0;
            //        m = curl_multi_info_read(multi_handle, &msgq);
            //        if(m && (m->msg == CURLMSG_DONE)) {
            //        CURL *e = m->easy_handle;
            //        //transfers--;
            //        curl_multi_remove_handle(multi_handle, e);
            //        curl_easy_cleanup(e);
            //        }
            //    } while(m);
            //    // ----- check what happens with packages [2]-----
    
    
            if(!mc && still_running)
            {
              mc = curl_multi_poll(multi_handle, NULL, 0, 1000, NULL);
            }
    
            // check result of performed
            if (mc)
            {
                TRACE_N_CONSOLE(WARNING," [WriterWinnum_mandrel] curl_multy_poll() failed, code: %d", (static_cast<int>(mc)));
            }
            // if there are still transfers, loop!

    } while (still_running);

        // --- remove all easy handles 
        // always cleanup 
        for (int i = 0; i < num_packages; ++i)
        {
            curl_easy_cleanup(vec_curl.at(i));
        }
        // --- close down a multi session 
        curl_multi_cleanup(multi_handle);

    }
    // ---- Way2 async sending data  [2]

    catch(TMKEXCEPTION& err)
    {
        err.what();
    }

    catch(...)
    {
        TRACE_N_CONSOLE(WARNING," [WriterWinnum_mandrel] something wrong in func: %s", __PRETTY_FUNCTION__);
    }

    return result;
    // TRACE_N_CONSOLE(WARNING,"WriterWinnum_mandrel::write( tmk::ns_connection_toDB::Connection_toDB&, tmk::common::Resul_base& ) - not implementet yet");
    // return 0;
} // end func write(Result_base& ref_object_res)



} // end namespace tmk::dbpg
