//------------------------------------------------------------------------------
//  Created     : 05.11.2021
//  Author      : Vadim Yarmushov, ...
//  ver         : 0.0.1
//  Description : tmk_saver_rawDataToSQLite_options.h - processing 
//                command-line options by boost/program_options.hpp 
//                for middle bock: middle_save_rawDataToSQLite
//
//
//------------------------------------------------------------------------------




#pragma once

#ifndef TMK_SAVER_RAWDATATOSQLITE_OPTIONS_H
#define TMK_SAVER_RAWDATATOSQLITE_OPTIONS_H

#include <libcommon/options/CommandLineParser.h>
#include <storage/image_types.h>
#include <boost/program_options.hpp>
#include <string>



namespace tmk 
{
namespace saver_SQLite 
{

enum class MODE_MIDDLE_SAVERAWDATA  { 
      NO_MODE
    , MODE_SAVE_RAWDATA_TODB                   // - save file in DB  without compress
    , MODE_LOAD_RAWDATA_ONHDD                  // - save all files on HDD from DB
    , MODE_LOADNNRECORD_ONHDD_WODECOMPRESS     // - save file on HDD from NN record DB without lzma decompress
    , MODE_LOADNNRECORD_ONHDD_WITHDECOMPRESS   // - save file on HDD from NN record DB with lzma decompress
    , MODE_SAVE_RAWDATA_TODB_WITH_LZMA         // - save file in DB  with lzma commpress
    , MODE_SAVE_RAWDATA_TODB_WITH_JPEGXR       // - save file in DB  with jpegXR loseless commpress
    , MODE_SAVE_RAWDATA_TODB_WITH_PNG          // - save file in DB  with PNG loseless commpress
    , MODE_MIXEDSAVE_TODB                      // - some file will save with lzma commpress, some will not, for example, if file have size < 100 000 bytes, then dont use compress
    
};

tmk::types::Type_ofCompress convertProgrammMode_toTypeCompress(MODE_MIDDLE_SAVERAWDATA mode);

    
void show_usage(const boost::program_options::options_description& desc);

struct SqlliteSaverOptions : public tmk::common::options::BaseOptions
{
    SqlliteSaverOptions();
    MODE_MIDDLE_SAVERAWDATA mode;
    size_t min_filesize;
    size_t id;
    std::string path_load;
    size_t record_From;
    size_t record_To;
    std::string typeFile;   
    bool t_test_mode;
    std::string t_filename;
    std::string t_path_test;
    static std::string GetDataPrefix(MODE_MIDDLE_SAVERAWDATA mode);
};

class LocalOptionsHolder
{
public:
    LocalOptionsHolder();
    struct local_options
    {
        local_options();
        bool writeDB;       
        bool load_onHDD;    
        bool test;          
        std::string path_load;     
        std::string path_test;     
        std::string filename;      
        std::string type_file;     
        size_t rec_from;      
        size_t rec_to;        
        size_t load_NN_wodec; 
        size_t load_NN_wdec;  
        bool use_lzma;      
        bool use_jpegXR;
        bool use_png;       
        size_t notzip_less;   
    };
    local_options _local_options;
};

    class SqlliteSaverCommandLineParser : 
        protected LocalOptionsHolder,
        public tmk::common::options::CommandLineParserBaseImpl<SqlliteSaverCommandLineParser,SqlliteSaverOptions>
    {
        
    public:
      friend class tmk::common::options::CommandLineParserBaseImpl<SqlliteSaverCommandLineParser,SqlliteSaverOptions>;
      SqlliteSaverCommandLineParser();
      SqlliteSaverCommandLineParser(int argc,char* argv[]);
      SqlliteSaverCommandLineParser(SqlliteSaverCommandLineParser&&) = default;
      SqlliteSaverCommandLineParser& operator=(SqlliteSaverCommandLineParser&&) = default;

      ~SqlliteSaverCommandLineParser()=default;
    public:
      SqlliteSaverCommandLineParser& Init(int argc,char* argv[],bool throwIfError = false);
      void ShowHelp() const;
    protected:
        void FillOptions();
        SqlliteSaverCommandLineParser& Init(bool throwIfError = false);
        static void show_usage(const boost::program_options::options_description& desc);
    };

} // end namespace program_options_saver_rawData
} // end namespace tmk


#endif // end TMK_SAVER_RAWDATATOSQLITE_OPTIONS_H


