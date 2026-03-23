#include <dbpg/tmk_writerWinnum_billet.h>
#include <dbpg/tmkexception.h>
#include <libcommon/aux/aux_time.h>
#include <dbpg/tmk_writerWinnum_XcommonFunctions.h>
#include <libcustomcompression/aux_compression.h>
#include <log/trace.h>                          // for show info on monitor use CONSOLE()

#include <boost/lexical_cast.hpp>

#include <dbpg/aux_dbpg.h>

#include <curl/curl.h>                          // include lib CURL 


namespace ts = tmk::storage;

namespace tmk::dbpg
{



using tmk::common::Result;

using tmk::common::Result_base;
using tmk::common::Result_billet;
using tmk::common::Result_Defect;
using tmk::common::Result_mandrel;
using tmk::common::Result_pipe;


WriterWinnum_billet::WriterWinnum_billet(const tmk::common::configuration::WinnumConnection_Config & winnumConfig)
        : _winnumConfig(winnumConfig)
{
}



// write in Winnum, return true - OK, false - error in process 
int  WriterWinnum_billet::writeToWinnum(
                                                        Connection_toDB& connection_toDB,
                                                  const ts::ObjectRef<ts::FrameData>& framedata_ref,
                                                  const ts::ObjectRef<ts::Frame>& frame_ref,
                                                  const ts::ObjectRef<ts::ObjectDescriptor>& Object_ref
                                                ) 
{

int result = static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_OK);
std::string func_name = "int td::WriterWinnum_billet::writeToWinnum( tmk::ns_connection_toDB::Connection_toDB&, const ts::ObjectRef<ts::FrameData>& , const ts::ObjectRef<ts::Frame>&, const ts::ObjectRef<ts::ObjectDescriptor>& )";

    try
    {
        // --- set time of event ---
        std::string myDate    = tmk::dbpg::AUX_DBPG::getDateString(framedata_ref.getPTR()->get_last_detection());
        std::string myTimeMS  = tmk::dbpg::AUX_DBPG::getTimeWithMSString(framedata_ref.getPTR()->get_last_detection());
        std::string str_space = "%20";
        std::string str_last_detection  = myDate + str_space + myTimeMS;
        std::string event_time = str_last_detection;

        DateForWinnum dateWinnum(event_time);
        CONSOLE("We work in writerWinnum for billet");
        // --- type of signal --- 
        std::map < std::string, std::string > map_signalMapper_billet =  
        {
            {"system_CVS",              "CVS"        },  // sign what this is company 'SKZ'
            {"object_id",               "CVS.D2"     },  // number record in DB
            //    {"object_id_from_start_day","CVS.D2.1"   },  // number record in DB from the start of the DayS
            {"last_detection",          "CVS.D2.2"   },  // time of the start proccesing billet
            {"diameter1",               "CVS.D2.2.1" },  // diameter of billet in the  start of billet
            {"diameter2",               "CVS.D2.2.2" },  // diameter of billet in the middle of billet
            {"diameter3",               "CVS.D2.2.3" },  // diameter of billet in the middle of billet
            {"length",                  "CVS.D2.2.4" },  // length of billet
            {"condition",               "CVS.D2.3"   },  // condition of the pipe (1- without defects, 0 - with defects)
            {"diameter_of_slice",       "CVS.D2.5."   },   // double diameter of slice from 0 till N  (for this case 0 till 101)
            {"systemBillet_error",      "CVS.D2.ERR" }   // i haven't this value, is a global system error,0 - no error, 1 - is a  error, call to SKZ
        };

        //------- object_id --- CVS.D2 -------
        dateWinnum.str_id    = map_signalMapper_billet.at("object_id");  // str_object_id 
        dateWinnum.str_value = boost::lexical_cast<std::string>(Object_ref.getPTR()->_id._id);
        dateWinnum.str_type  = "LONG";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- object_id --- CVS.D2.1 ------- time from the start of the day - i still have not all date
        // dateWinnum.str_id    = map_signalMapper_billet.at("object_id_from_start_day");       // str_object_id_from_start_day
        // dateWinnum.str_value = .... // ??? 
        // dateWinnum.str_type  = "INT";
        // make_partWinnumRecord( dateWinnum, map_regularTypeSignal);
        //------- last_detection --- CVS.D2.2 ---------
        dateWinnum.str_id     = map_signalMapper_billet.at("last_detection");      // str_last_detection
        dateWinnum.str_value  = str_last_detection;
        dateWinnum.str_type  = "DATETIME";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- condition --- CVS.D2.3 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("condition");             // str_condition
        size_t numbers_defects = framedata_ref.getPTR()->get_condition();
        dateWinnum.str_value = (numbers_defects > 0)? "0": "1";                     // condition of billet, 0 - we have defects, 1 - we haven't defects
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- diameter1 --- CVS.D2.2.1 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter1");             // str_diameter1 
        unsigned short v_diameter1 = boost::numeric_cast<unsigned short>(framedata_ref.getPTR()->get_diameter1());
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter1);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- diameter2 --- CVS.D2.2.2 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter2");             // str_diameter2 
        unsigned short v_diameter2 = boost::numeric_cast<unsigned short>(framedata_ref.getPTR()->get_diameter2());
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter2);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- diameter3 --- CVS.D2.2.3 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter3");             // str_diameter3 
        unsigned short v_diameter3 = boost::numeric_cast<unsigned short>(framedata_ref.getPTR()->get_diameter3());
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter3);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- length --- CVS.D2.2.4 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("length");             // str_length
        unsigned short v_length = boost::numeric_cast<unsigned short>(framedata_ref.getPTR()->get_length());
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_length);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        // --- "systemBillet_error",  ------ "CVS.D2.ERR"
        dateWinnum.str_id    = map_signalMapper_billet.at("systemBillet_error");      // general system_error, we haven't now such sign
        dateWinnum.str_value = (framedata_ref.getPTR()->get_condition())? "1": "0"; // 0 - no Errors, 1 - we have Error ???? condition TRUE  or False we will use in good mode? 
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        //-----------------------------
        // we fill DateForWinnum
        std::string str_winnum_url = connection_toDB.get_jsonInfoBlocks().winnumConfig.get_partConnectionString();
        CONSOLE("Winnum_URL: %s", str_winnum_url);                                // url to winnum
        CONSOLE("all data was show");                                             // we made flush for string

        // ---- Way2 async sending data  [1]
        // --- Send packeges ---
        // int num_packages = dateWinnum.vec_id.size();  // how many packeges we will send
        // for (int i= 0; i < num_packages; ++i) {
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
                CONSOLE("package for Winnum: %s", result_data_string); // url to winnum 
                // First set the URL that is about to receive our GET
                curl_easy_setopt(vec_curl.at(i), CURLOPT_URL, result_data_string.c_str());
                // pointed func for save the answer from other computer
                curl_multi_add_handle(multi_handle, vec_curl.at(i));
            }
            // something wrong
            else
            {
                CONSOLE("CURL not initialized! in func:  %s", func_name); 
                throw (TMKEXCEPTION(func_name, "ERROR_LIBCURL_NOT_INITIALIZED"  )); // ERROR_LIBCURL_NOT_INITIALIZED
                return static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_SOMETHING_BAD);
            }
        }  // end for (int i = 0; i < num_packages; ++i)
           // now send all packages
        int still_running;
        do
        {
            mc = curl_multi_perform(multi_handle, &still_running);
            /*
            // ----- check what happens with packages [1]-----
            struct CURLMsg *m;
            do
            {
                int msgq = 0;
                m = curl_multi_info_read(multi_handle, &msgq);
                if(m && (m->msg == CURLMSG_DONE))
                {
                    CURL *e = m->easy_handle;
                    //transfers--;
                    curl_multi_remove_handle(multi_handle, e);
                    curl_easy_cleanup(e);
                }
            } while(m);
            // ----- check what happens with packages [2]-----
            */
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
} // end func writeToWinnum()



int WriterWinnum_billet::write(tmk::common::Result& object_res)
{
    
int result = static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_OK);
std::string func_name = "int td::WriterWinnum_billet::writeToWinnum( onnection_toDB& connection_toDB, tmk::common::Result object_res )";

    try
    {

        // --- set time of event ---
        
        std::string event_time = object_res.get_time_forWinnum();


        DateForWinnum dateWinnum(event_time);

        CONSOLE("We work in writerWinnum for billet");
        // --- type of signal --- 
        std::map < std::string, std::string > map_signalMapper_billet =  
        {
            {"system_CVS",              "CVS"        },  // sign what this is company 'SKZ'
            // {"object_id",               "CVS.D2"     },  // number record in DB
            // {"object_id_from_start_day","CVS.D2.1"   },  // number record in DB from the start of the DayS
            {"last_detection",          "CVS.D2.2"   },  // time of the start proccesing billet
            {"diameter1",               "CVS.D2.2.1" },  // diameter of billet in the  start of billet
            {"diameter2",               "CVS.D2.2.2" },  // diameter of billet in the middle of billet
            {"diameter3",               "CVS.D2.2.3" },  // diameter of billet in the middle of billet
            {"length",                  "CVS.D2.2.4" },  // length of billet
            {"condition",               "CVS.D2.3"   },  // condition of the pipe (1- without defects, 0 - with defects)
            {"diameter_of_slice",       "CVS.D2.5."   },  // double diameter of slice from 0 till N  (for this case 0 till 101)
            {"systemBillet_error",      "CVS.D2.ERR" }   // i haven't this value, is a global system error,0 - no error, 1 - is a  error, call to SKZ
        };
          
        //------- object_id --- CVS.D2 -------
        // dateWinnum.str_id    = map_signalMapper_billet.at("object_id");  // str_object_id 
        // dateWinnum.str_value = boost::lexical_cast<std::string>(Object_ref.getPTR()->_id._id);
        // dateWinnum.str_type  = "LONG";
        // make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- object_id --- CVS.D2.1 ------- time from the start of the day - i still have not all date
        // dateWinnum.str_id    = map_signalMapper_billet.at("object_id_from_start_day");       // str_object_id_from_start_day
        // dateWinnum.str_value = .... // ??? 
        // dateWinnum.str_type  = "INT";
        // make_partWinnumRecord( dateWinnum, map_regularTypeSignal);
        //------- last_detection --- CVS.D2.2 ---------
        dateWinnum.str_id     = map_signalMapper_billet.at("last_detection");      // str_last_detection
        dateWinnum.str_value  = object_res.get_time_forWinnum();
        dateWinnum.str_type  = "DATETIME";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- condition --- CVS.D2.3 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("condition");             // str_condition
        size_t numbers_defects = 0;
        dateWinnum.str_value = (numbers_defects > 0)? "0": "1";                     // condition of billet, 0 - we have defects, 1 - we haven't defects
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- diameter1 --- CVS.D2.2.1 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter1");                // str_diameter1 
        unsigned short v_diameter1 = (unsigned short) object_res.get_diameter_start(); // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter1);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- diameter2 --- CVS.D2.2.2 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter2");                 // str_diameter2 
        unsigned short v_diameter2 = (unsigned short) object_res.get_diameter_middle(); // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter2);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- diameter3 --- CVS.D2.2.3 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter3");             // str_diameter3 
        unsigned short v_diameter3 = (unsigned short) object_res.get_diameter_end(); // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter3);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        //------- length --- CVS.D2.2.4 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("length");             // str_length
        unsigned short v_length = (unsigned short) object_res.get_length(); // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_length);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        // --- "systemBillet_error",  ------ "CVS.D2.ERR"
        dateWinnum.str_id    = map_signalMapper_billet.at("systemBillet_error");       // general system_error, we haven't now such sign
        dateWinnum.str_value =  "0";  // TO DO !!!                                     //  0 - no Errors, 1 - we have Error ???? condition TRUE  or False we will use in good mode? 
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        //-----------------------------
        // we fill DateForWinnum
        std::string str_winnum_url = _winnumConfig.get_partConnectionString();
        CONSOLE("Winnum_URL: %s", str_winnum_url);                                // url to winnum
        CONSOLE("all data was show");                                             // we made flush for string
        // CONSOLE("Test string for check GET: %s", test_data_string);            // Debug test string // res should return: OK,GET,query_string par_1=foo&par_2=bar

        // ---- Way2 async sending data  [1]
        // --- Send packeges ---
        // int num_packages = dateWinnum.vec_id.size();  // how many packeges we will send
        // for (int i= 0; i < num_packages; ++i) {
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
                CONSOLE("package for Winnum: %s", result_data_string); // url to winnum 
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
                CONSOLE("CURL not initialized! in func:  %s", func_name); 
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
    catch(TMKEXCEPTION& err) 
    {
        err.what();
        throw;
    }
    catch(...)
    {
        CONSOLE("Something bad in func: %s", func_name);
        throw;
    }
   
    return result;

    // TRACE_N_CONSOLE(WARNING,"WriterWinnum_billet::write( tmk::ns_connection_toDB::Connection_toDB&, tmk::common::Result_base& ) - not implementet yet");
    // return 0;
} // end func write(Result_base& ref_object_res) 







int WriterWinnum_billet::write(Result_base& ref_object_res) 
{

    int result = static_cast<int>(TMK_ERRORS_WINNUM_WRITER::ERROR_OK);
    std::string func_name = "int td::WriterWinnum_billet::writeToWinnum( onnection_toDB& connection_toDB, tmk::common::Result object_res )";
    using tmk::dbpg::DateForWinnum;

    try
    {
        Result_billet&  object_res = static_cast<Result_billet&>(ref_object_res);

        std::string event_time = object_res.get_time_forWinnum();
        DateForWinnum dateWinnum(event_time);

        CONSOLE("We work in writerWinnum for billet");
        // --- type of signal --- 
        std::map < std::string, std::string > map_signalMapper_billet =  
        {
            {"system_CVS",              "CVS"        },  // sign what this is company 'SKZ'
        //  {"object_id",               "CVS.D2"     },  // number record in DB                               // TODO !!!
        //  {"object_id_from_start_day","CVS.D2.1"   },  // number record in DB from the start of the DayS    // TODO !!!
            {"last_detection",          "CVS.D2.2"   },  // time of the start proccesing billet
            {"diameter1",               "CVS.D2.2.1" },  // diameter of billet in the  start of billet
            {"diameter2",               "CVS.D2.2.2" },  // diameter of billet in the middle of billet
            {"diameter3",               "CVS.D2.2.3" },  // diameter of billet in the middle of billet
            {"length",                  "CVS.D2.2.4" },  // length of billet
            {"condition",               "CVS.D2.3"   },  // condition of the pipe (1- without defects, 0 - with defects)
            {"diameter_of_slice",       "CVS.D2.5."  },  // double diameter of slice - from 0 till N  (for this case 0 till 101)
            {"systemBillet_error",      "CVS.D2.ERR" }   // i haven't this value, is a global system error,0 - no error, 1 - is a  error, call to SKZ
        };
          
        //------- object_id --- CVS.D2 -------   // TODO !!!
        //    dateWinnum.str_id    = map_signalMapper_billet.at("object_id");  // str_object_id 
        //    // dateWinnum.str_value = boost::lexical_cast<std::string>(Object_ref.getPTR()->_id._id); // ???  _id._id or _id._name
        //    //uint64_t v_id = static_cast<uint64_t>(Object_ref.getPTR()->_id._id); // ???  _id._id or _id._name
        //    dateWinnum.str_value = boost::lexical_cast<std::string>(Object_ref.getPTR()->_id._id);
        //    dateWinnum.str_type  = "LONG";
        //    make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        //------- object_id --- CVS.D2.1 -------  // TODO !!! time from the start of the day - i still have not all date
        //    dateWinnum.str_id    = map_signalMapper_billet.at("object_id_from_start_day");       // str_object_id_from_start_day
        //    dateWinnum.str_value = .... // ??? 
        //    dateWinnum.str_type  = "INT";
        //    make_partWinnumRecord( dateWinnum, map_nonRegularTypeSignal);
        
        //------- last_detection --- CVS.D2.2 ---------
        dateWinnum.str_id     = map_signalMapper_billet.at("last_detection");      // str_last_detection
        dateWinnum.str_value  = object_res.get_time_forWinnum();
        dateWinnum.str_type   = "DATETIME";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        
        //------- condition --- CVS.D2.3 --------  WARNING !!! CVS.D2.3 --- получаю из Result_billet но не использую, такой переменной нет в списке переменной там нет 
        dateWinnum.str_id  = map_signalMapper_billet.at("condition");             // str_condition
        size_t numbers_defects = 0; 
        dateWinnum.str_value = (numbers_defects > 0)? "0": "1";                   // condition of billet, 0 - we have defects, 1 - we haven't defects
        // or 
        // dateWinnum.str_value =  object_res.get_condition();                    // condition of billet we get from result_bullet.condition
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
        
        //------- diameter_start --- CVS.D2.2.1 --------  
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter1");                 // str_diameter1   - 
        unsigned short v_diameter1 = (unsigned short) object_res.get_diameter_start();  // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter1);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        //------- diameter_middle --- CVS.D2.2.2 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter2");                 // str_diameter2 
        // unsigned short v_diameter2 = boost::numeric_cast<unsigned short>(framedata_ref.getPTR()->get_diameter2());
        unsigned short v_diameter2 = (unsigned short) object_res.get_diameter_middle(); // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter2);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        //------- diameter_end --- CVS.D2.2.3 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("diameter3");                 // str_diameter3 
        // unsigned short v_diameter3 = boost::numeric_cast<unsigned short>(framedata_ref.getPTR()->get_diameter3());
        unsigned short v_diameter3 = (unsigned short) object_res.get_diameter_end();    // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter3);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        //------- length --- CVS.D2.2.4 --------
        dateWinnum.str_id    = map_signalMapper_billet.at("length");                    // str_length
        // unsigned short v_length = boost::numeric_cast<unsigned short>(framedata_ref.getPTR()->get_length());
        unsigned short v_length = (unsigned short) object_res.get_length(); // WARNING!!! in Winnum can be error, we transform double to unsigned short
        dateWinnum.str_value = boost::lexical_cast<std::string>(v_length);
        dateWinnum.str_type  = "INT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        // --- "systemBillet_error",  ------ "CVS.D2.ERR"
        dateWinnum.str_id    = map_signalMapper_billet.at("systemBillet_error");       //  general system_error, we haven't now such sign
        // dateWinnum.str_value = (framedata_ref.getPTR()->get_condition())? "1": "0"; //  0 - no Errors, 1 - we have Error ???? condition TRUE  or False we will use in good mode? 
        dateWinnum.str_value =  "0";  // TO DO !!!                                     //  0 - no Errors, 1 - we have Error ???? condition TRUE  or False we will use in good mode? 
        dateWinnum.str_type  = "BIT";
        make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);

        // --- diametrs_of_slices CVS.D2.5.1 ... CVS.D2.5.102
        // --- now save info about diameters of slices of billet    CVS.D2.5.1 till  CVS.D2.5.N , where N = 102
        size_t number_slices = (object_res.get_vec_diameters_of_billet_slice()).size();
        if (number_slices > 0 )
        {
       
           for (size_t i = 0; i < number_slices; ++i)
           {
                size_t res_number_slice = i + 1;
                std::string str_number_slice = boost::lexical_cast<std::string>(res_number_slice);

                 dateWinnum.str_id    = map_signalMapper_billet.at("diameter_of_slice") + str_number_slice;               // str_diameter3 
                 unsigned short v_diameter_of_slice = (unsigned short) object_res.get_vec_diameters_of_billet_slice()[i]; // WARNING!!! in Winnum can be error, we transform double to unsigned short
                 dateWinnum.str_value = boost::lexical_cast<std::string>(v_diameter_of_slice);
                 dateWinnum.str_type  = "INT";
                 make_partWinnumRecord( dateWinnum, dateWinnum.map_regularTypeSignal);
           }
        }


        //-----------------------------
        
        // we fill DateForWinnum
        
        //std::string str_winnum_url = _connection_toDB.get_jsonInfoBlocks().winnumConfig.get_partConnectionString();
        std::string str_winnum_url = _winnumConfig.get_partConnectionString();
        
        CONSOLE("Winnum_URL: %s", str_winnum_url);                                // url to winnum
        // CONSOLE("WinnumConectionString: %s", result_data_string);              // Debug string
        CONSOLE("all data was show");                                             // we made flush for string
        // CONSOLE("Test string for check GET: %s", test_data_string);            // Debug test string // res should return: OK,GET,query_string par_1=foo&par_2=bar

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
                CONSOLE("package for Winnum: %s", result_data_string); // url to winnum 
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
                CONSOLE("CURL not initialized! in func:  %s", func_name); 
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
    catch(TMKEXCEPTION& err) 
    {
        err.what();
    }
    catch(...)
    {
        TRACE_N_CONSOLE(WARNING," [WriterWinnum_billet] something wrong in func: %s", __PRETTY_FUNCTION__);
        // CONSOLE("Something bad in func: %s", func_name);
    }
   
    return result;

    // TRACE_N_CONSOLE(WARNING,"WriterWinnum_billet::write( tmk::ns_connection_toDB::Connection_toDB&, tmk::common::Result_base& ) - not implementet yet");
    // return 0;
} // end func write(Result_base& ref_object_res) 





} // end namespace tmk::dbpg
