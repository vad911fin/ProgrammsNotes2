//------------------------------------------------------------------------------
//  Created     : 27.09.2021
//  Author      : Vadim Yarmushov, ...
//  ver         : 0.0.1
//  Description : middle_taskSaveToDB_options.h - processing command-line options
//  by boost/program_options.hpp
//
//
//------------------------------------------------------------------------------
#pragma once

#ifndef MIDDLE_TASKSAVETODB_OPTIONS_H
#define MIDDLE_TASKSAVETODB_OPTIONS_H


#include <libcommon/options/CommandLineParser.h>

// #include <boost/optional.hpp>
#include <boost/optional/optional_io.hpp>
#include <boost/program_options.hpp>

#include <string>
#include <optional>

namespace tmk::program_options
{

enum class MODE_MIDDLE_BLOCKDB  { 
                                  NO_MODE, 
                                  MODE_DB,
                                  MODE_WINNUM,
                                  MODE_DB_RB,       // work with ringbuffer
                                  MODE_WINNUM_RB    // work with ringbuffer
                                };

struct DatasenderOptions : public tmk::common::options::BaseOptions
{
    DatasenderOptions();
    MODE_MIDDLE_BLOCKDB  mode;        // mode of work of application dataSenderSQLite
    std::string          nameRB;      // name of ringbuffer
    std::string          nameSegment; // name of shm segment
};


class DatasenderCommandLineParser : public tmk::common::options::CommandLineParserBaseImpl<DatasenderCommandLineParser, DatasenderOptions>
{
    public:
        DatasenderCommandLineParser(int argc,char* argv[]);
        DatasenderCommandLineParser();
        
        DatasenderCommandLineParser(DatasenderCommandLineParser&&)            = default;
        DatasenderCommandLineParser& operator=(DatasenderCommandLineParser&&) = default;

        void FillOptions();
        DatasenderCommandLineParser& Init(bool throwIfError = false);
        void ShowHelp() const;
        
    private:
//        boost::optional<bool> _isExist_modeDB;
//        boost::optional<bool> _isExist_modeWinnum;
        boost::optional<int> _isExist_DB_RB;           // work with ringbuffer
        boost::optional<int> _isExist_Winnum_RB;       // work with ringbuffer
}; 



// return 0 if all OK,
// or >0  if something wrong
std::optional<DatasenderOptions> parsing_programm_options(  int argc, char* argv[]);

void show_usage(const boost::program_options::options_description& desc);

}  // end namespace tmk::program_options


#endif



