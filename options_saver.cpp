#include <saverSQLite/tmk_saver_rawDataToSQLite_options.h>
#include <log/trace.h>
#include <libcommon/tmk_assert.h>

#include <boost/program_options/errors.hpp>

#include <fmt/core.h>
#include <fmt/printf.h>
#include <fmt/color.h>   // color 
#include <fmt/chrono.h>

//#define USE_DEFAULT_DEBUG_SETTINGS


namespace tmk 
{
using types::ImageInfo;
using types::Type_ofCompress;
using types::TYPE_EXTENSION;
namespace saver_SQLite 
{



Type_ofCompress convertProgrammMode_toTypeCompress(const MODE_MIDDLE_SAVERAWDATA mode)
{
  
    Type_ofCompress type_compressed = Type_ofCompress::COMPRESSION_TYPE_NOTDEFINED;
    switch (mode)
    {
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB:
        {
            return Type_ofCompress::COMPRESSION_TYPE_NONE;
            break;
        }
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_PNG:   
        {
            return  Type_ofCompress::COMPRESSION_TYPE_PNG;
            break;
        }
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_LZMA:  
        {
            return Type_ofCompress::COMPRESSION_TYPE_LZMA;
            break;
        }
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_JPEGXR:
        {
            return Type_ofCompress::COMPRESSION_TYPE_JPEGXR;
            break;
        }
        default:    
        {
            COMMON_ASSERT(false,true,"Bad working mode %d",mode);
        }
        break;
    }
}

namespace po = boost::program_options;

LocalOptionsHolder::LocalOptionsHolder():_local_options()
{}


LocalOptionsHolder::local_options::local_options():    
        writeDB(false), load_onHDD(false),   test(false),   path_load{},path_test{},
        filename{},     type_file{"png"},    rec_from(0),   rec_to(0),  load_NN_wodec(0), 
        load_NN_wdec(0), use_lzma(false),    use_jpegXR(false),use_png(false), notzip_less(0)
{}   

SqlliteSaverOptions::SqlliteSaverOptions():BaseOptions()
{}



std::string SqlliteSaverOptions::GetDataPrefix(MODE_MIDDLE_SAVERAWDATA mode)
{

    /*"RAW", "PNG", "JPEGXR", "DAT", "LZMA", "PBM"*/
    switch (mode)
    {
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_LZMA       :
        {
            return ImageInfo::Format2String(TYPE_EXTENSION::LZMA);
            break;
        }
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_JPEGXR     :
        {
            return ImageInfo::Format2String(TYPE_EXTENSION::JPEGXR);
            break;
        }
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_PNG        :
        {
            return ImageInfo::Format2String(TYPE_EXTENSION::PNG);
            break;
        }
        case MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB        :
        {
            //FIXME remove literal here
            return "RAW";
            break;
        }
    
    default:
        return "RAW";
    }
}

SqlliteSaverCommandLineParser::SqlliteSaverCommandLineParser(): 
    SqlliteSaverCommandLineParser(0,nullptr)
{}

void SqlliteSaverCommandLineParser::ShowHelp() const
{
    show_usage(*_pDesc);
}

SqlliteSaverCommandLineParser::SqlliteSaverCommandLineParser(int argc,char* argv[]) 
    :   LocalOptionsHolder(),
        RootType(argc,argv)
{
}

void SqlliteSaverCommandLineParser::FillOptions()
{
    _local_options = local_options{};
    RootType::FillOptions();
    po::options_description& root = *_pDesc;
    po::options_description desc("specific options");
    desc.add_options()
    (   "writeDB",       
        po::value<bool>(&_local_options.writeDB)->implicit_value(true),     
        "middle block save raw data to DB SQLite, default no compression"                 )
    (   "load_onHDD",    
        po::value<bool>(&_local_options.load_onHDD)->implicit_value(true),  
        "middle block load data from DB to HDD, default load all records from DB"         )
    (   "test",          
        po::value<bool>(&_local_options.test)->implicit_value(true),        
        "middle block work in test mode: load data from from folder /path_test/ and store this images in SQLite DB")
    (   "path_load",     
        po::value<std::string>(& _local_options.path_load),                 
        "path for loading files with blob data from SQLite"                               )
    (   "path_test",     
        po::value<std::string>(& _local_options.path_test),  
        "use in test mode, path for loading images as source of data for storing in DB"   )
    (   "filename",      
        po::value<std::string>(& _local_options.filename),  
        "name of file which will store in path: path_test example: --filename=image"       )
    (   "type_file",     
        po::value<std::string>( & _local_options.type_file),  
        "the type of file you want to get, example: DAT, PNG, BMP, RAW"                    )
    (   "rec_from",      
        po::value<size_t>(& _local_options.rec_from)->default_value(std::numeric_limits<size_t>::max()),       
        "record of start range from which we will load files with blob data"              )
    (   "rec_to",        
        po::value<size_t>(& _local_options.rec_to)->default_value(std::numeric_limits<size_t>::max()),       
        "record of end range from which we will load files with blob data"                )
    (   "load_NN_wodec", 
        po::value<size_t>(& _local_options.load_NN_wodec)->default_value(std::numeric_limits<size_t>::max()),       
        "middle block load data from one NN record from DB to HDD without lzma decoding"  )
    (   "load_NN_wdec",  
        po::value<size_t>(& _local_options.load_NN_wdec)->default_value(std::numeric_limits<size_t>::max()),       
        "middle block load data from one NN record from DB to HDD with lzma decoding"     )
    (   "use_lzma",      
        po::value<bool>(& _local_options.use_lzma)->implicit_value(true),                           
        "use lzma compression for saving data to DB, default no compression lzma"         ) 
    (   "use_jpegXR",
        po::value<bool>(& _local_options.use_jpegXR)->implicit_value(true),
        "use jpegXR compression for saving data to DB"                                    ) 
    (   "use_png",
        po::value<bool>(& _local_options.use_png)->implicit_value(true),                                  
        "use png loseless compression for saving data to DB"                              ) 
    (   "notzip_less",   
        po::value<size_t>(&_local_options.notzip_less)->default_value(std::numeric_limits<size_t>::max()) ,          
        "not compress files with size smaller than NNN bytes"                             );
    root.add(desc);
}

SqlliteSaverCommandLineParser& SqlliteSaverCommandLineParser::Init(bool throwIfError)
{

    namespace tt = tmk::types;
    try
    {
        if(_argc <= 1)
        {
            _justToShowHelp = true;
            return *this;
        }
        po::store(po::parse_command_line(_argc,_argv,*_pDesc),_variablesMap);
        po::notify(_variablesMap);
        _justToShowHelp= (_variablesMap.count("help") > 0);
        if(_justToShowHelp)
        {
            return *this;
        }
#ifdef USE_DEFAULT_DEBUG_SETTINGS
        mode = MODE_MIDDLE_SAVERAWDATA::MODE_LOAD_RAWDATA_ONHDD;
        mode = MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_JPEGXR;
        record_From = 1;
        record_To = 1;
        path_load   = "/home/vadim/img_client";

        typeFile     = "png";
        result       = 0;
        t_path_test  = "/home/vadim/img_client/IMG00000000000000000740.png";  // file which will source for saving in DB
        return *this;
#endif            
        if (    (_variablesMap.size() == 0)             ||
                (   ! _local_options.writeDB        && 
                    ! _local_options.load_onHDD     &&
                     (_local_options.load_NN_wdec   !=  std::numeric_limits<size_t>::max()) &&
                     (_local_options.load_NN_wodec  != std::numeric_limits<size_t>::max())  
                )
           )
        {
            _justToShowHelp = true;
            return *this;
        }
        this->_Options.t_test_mode = _local_options.test && !_local_options.path_test.empty();
        this->_Options.t_path_test = _local_options.path_test;  
        this->_Options.t_filename = _local_options.filename;
        if(_local_options.load_NN_wodec != std::numeric_limits<size_t>::max() )
        {
            if(_local_options.load_NN_wodec == 0)
            {
                _justToShowHelp = true;
                CONSOLE("We cant  load data from 0th record DB on HDD, id index of DB should start from 1");
                return *this;
            }
            this->_Options.id = _local_options.load_NN_wodec; 
            CONSOLE("We will load data from %zu record DB on HDD without lzma decompress ", _Options.id);
            _Options.mode = MODE_MIDDLE_SAVERAWDATA::MODE_LOADNNRECORD_ONHDD_WODECOMPRESS;
            return *this;
        }

        if(_local_options.load_NN_wdec != std::numeric_limits<size_t>::max())
        {
            _Options.id = _local_options.load_NN_wdec;
            if(_Options.id == 0 ) {
              CONSOLE("\nWe cant  load data from  0th record DB on HDD, id index of DB should start from 1");
              _justToShowHelp = true;
              return *this;  
            }
            CONSOLE("We will load data from  %zu record DB on HDD with lzma decompress", _Options.id );
            _Options.mode = MODE_MIDDLE_SAVERAWDATA::MODE_LOADNNRECORD_ONHDD_WITHDECOMPRESS;\
            return *this;
        }

        if(_local_options.load_onHDD)
        {
            CONSOLE("We will load data on HDD ");
            _Options.mode = MODE_MIDDLE_SAVERAWDATA::MODE_LOAD_RAWDATA_ONHDD;
            _Options.path_load = _local_options.path_load;
            _Options.record_From = _local_options.rec_from == std::numeric_limits<size_t>::max() ? 0: _local_options.rec_from;
            _Options.record_To = _local_options.rec_to == std::numeric_limits<size_t>::max() ? 0: _local_options.rec_to;
            _Options.typeFile = _local_options.type_file;
            return *this;
        }


        _Options.mode = MODE_MIDDLE_SAVERAWDATA::NO_MODE;
        if( _local_options.writeDB )
        {
            if(_local_options.use_lzma)
            {
                _Options.mode = (_local_options.notzip_less == std::numeric_limits<size_t>::max()) 
                                    ?   MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_LZMA : 
                                        MODE_MIDDLE_SAVERAWDATA::MODE_MIXEDSAVE_TODB;
                _Options.min_filesize = _local_options.notzip_less == std::numeric_limits<size_t>::max() ? 0 : _local_options.notzip_less;  // store data about min file size for compress
                CONSOLE("We will write raw data to DB SQLite with lzma compress\n \
                         files with size equal or less than %zu bytes  will not compress\n", _local_options.notzip_less);
                return *this;
            }
            if(_local_options.use_jpegXR)
            {
                CONSOLE("nWe will write raw data to DB SQLite with jpegXR compress");
                _Options.mode = MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_JPEGXR;
                return *this;
            }
            if( _local_options.use_png )
            {
                CONSOLE("We will write raw data to DB SQLite with png compress");
                _Options.mode = MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB_WITH_PNG;
                return *this;
            }
            _Options.mode = MODE_MIDDLE_SAVERAWDATA::MODE_SAVE_RAWDATA_TODB;
            CONSOLE("We will write raw data to DB SQLite without lzma compress");
            return *this;         
        } 
        return *this;
    }
    catch(const po::error& ex)
    {
        TRACE_N_CONSOLE(WARNING,
                        "while parsing command line \n\"%s\"\nerror was caught:\n\"%s\"",
                        _commandLine,ex.what());
        _Options = SqlliteSaverOptions{};
        if(throwIfError)
        {
            throw;
        }
    }
    catch(...)
    {
        COMMON_ASSERT(false,true,"while parsing command line \n\"%s\"\nunknown error was caught",
                        _commandLine);
    }
    return *this;
}






// path_load  rec_from  rec_to
void SqlliteSaverCommandLineParser::show_usage(const po::options_description& desc)
{

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nUsage:   ./saver_RawDataToSQLite --[option] --[option]\n");
    
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: show this usage with help's comments");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample : ./saver_RawDataToSQLite --help\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: write blob data in SQLite DB with lzma compress, ");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample : ./saver_RawDataToSQLite --writeDB --use_lzma\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: write blob data in SQLite DB with as PNG picture, ");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nsample : ./saver_RawDataToSQLite --writeDB --use_png\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: write blob data in SQLite DB with as jpegXR picture, ");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nsample : ./saver_RawDataToSQLite --writeDB --use_jpegXR\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: write blob data in SQLite DB with lzma compress, ");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold," if size of data blob less then 100 000 bytes, then lzma compress will not use :");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample : ./saver_RawDataToSQLite --writeDB --use_lzma --notzip_less=100000\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: write blob data in SQLite DB without any compress,  write only raw data");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample :  ./saver_RawDataToSQLite --writeDB\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: load all data default in same folder where this application");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample :  ./saver_RawDataToSQLite --load_onHDD                                 \n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: load all data in folder pic in path: /home/vadim/pic  :");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample :  ./saver_RawDataToSQLite --load_onHDD  --path_load=/home/vadim/pic   \n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: load all data in range records_from = 5, records_to = 10 folder pic in path: /home/vadim/pic  :");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample : ./saver_RawDataToSQLite --load_onHDD --path_load=/home/vadim/pic --rec_from=5 --rec_to=10   \n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: load all data in range records_from = 5, records_to = 10 folder pic in path, type of file = png: /home/vadim/pic  :");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: type of file = png (can be: png bmp tiff)  ");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample : ./saver_RawDataToSQLite --load_onHDD --path_load=/home/vadim/pic --rec_from=5 --rec_to=10  --type_file=png \n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: load record with N = 3121 in current folder without decoding lzma:");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample : ./saver_RawDataToSQLite --load_NN_wodec=3121\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nExample: load record with N = 3848 in current folder with decoding lzma:");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample : ./saver_RawDataToSQLite --load_NN_wdec=3848\n");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\n{}\n", desc);

}


} // end namespace program_options_saver_rawData
} // end tmk

