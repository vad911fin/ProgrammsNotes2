#include <libdataSender/middle_taskSaveToDB_options.h>
#include <log/trace.h>                          // for show info on monitor

#include <iostream>


namespace po = boost::program_options;

namespace tmk::program_options 
{


DatasenderOptions:: DatasenderOptions()
    : BaseOptions(std::string()),
      mode(MODE_MIDDLE_BLOCKDB::NO_MODE),
      nameRB(std::string()),
      nameSegment(std::string())
{
}

DatasenderCommandLineParser:: DatasenderCommandLineParser(int argc, char* argv[])
    :   RootType(argc, argv)
{}

DatasenderCommandLineParser:: DatasenderCommandLineParser()
    :  DatasenderCommandLineParser(0, nullptr)
{}

void DatasenderCommandLineParser::ShowHelp() const
{
    CONSOLE("%s", *_pDesc);
}


void DatasenderCommandLineParser::FillOptions()
{
    _Options = DatasenderOptions{};
    RootType::FillOptions();
    po::options_description& root = *_pDesc;
    po::options_description desc("specific options");

    desc.add_options()
    // ( "modeDB",      po::value             (&_isExist_modeDB     )->implicit_value(0), "middle block work with DB Postgresql" )    // old version Kate's pipeline
    // ( "modeWinnum",  po::value             (&_isExist_modeWinnum )->implicit_value(0), "middle block work with Winnum"        )    // old version Kate's pipeline
    ( "DB",          po::value             (&_isExist_DB_RB      )->implicit_value(1), "iddle block work with DB Postgresql"  )    // new version Oleg's pipeline, read from ringbuffer
    ( "Winnum",      po::value             (&_isExist_Winnum_RB  )->implicit_value(1), "middle block work with Winnum"        )    // new version Oleg's pipeline, read from ringbuffer
    ( "nameRB",      po::value<std::string>(&_Options.nameRB     ),                    "name of Ringbuffer"                   )    // new version Oleg's pipeline
    ( "nameSegment", po::value<std::string>(&_Options.nameSegment),                    "name of shm segment"                  );   // new version Oleg's pipeline

    TRACE_N_CONSOLE(INFO, "[Datasender in func FillOption]: will use RBname: %s", _Options.nameRB);
    root.add(desc);
}


DatasenderCommandLineParser& DatasenderCommandLineParser::Init(bool throwIfError)
{
    int count_Options = 0;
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

        //TRACE_N_CONSOLE(INFO, "[Datasender in func FillOption]:_isExist_Winnum_RB.value() : %s",fmt::v7::format("{0}",_isExist_Winnum_RB) );
        //TRACE_N_CONSOLE(INFO, "[Datasender in func FillOption]:_isExist_DB_RB.value() :%s",fmt::v7::format("{0}",_isExist_Winnum_RB)     );

        if((_isExist_DB_RB && _isExist_DB_RB.value()==1) && !(_isExist_Winnum_RB && _isExist_Winnum_RB.value()==1))
        {
            CONSOLE ("[datasender Winnum DB] :  you choose send to DB"); 
            _Options.mode = MODE_MIDDLE_BLOCKDB::MODE_DB_RB;
            ++count_Options;
        }
        else 
        {
            if(!(_isExist_DB_RB && _isExist_DB_RB.value()==1) && (_isExist_Winnum_RB && _isExist_Winnum_RB.value()==1))
            {
                CONSOLE ("[datasender Winnum DB] :  you choose send to Winnum"); 
                _Options.mode = MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB;
                ++count_Options;
            }
            
        }
        if ( count_Options == 0 ) 
        {
            CONSOLE ("incorect mode of programm");
        }
        
    }
    catch(const std::exception& ex)
    {
        TRACE_N_CONSOLE(ERROR,"%s Exception \"%s\"",__FUNCTION__,ex.what());
        _Options = DatasenderOptions{};
        if(throwIfError)
        {
            throw;
        }
    }
    return *this;
}




std::optional<DatasenderOptions> parsing_programm_options(int argc, char* argv[])
{
    std::optional<DatasenderOptions> ret;
    DatasenderCommandLineParser parser(argc,argv);
    
    if(parser.JustDisplayHelp())
    {
        parser.ShowHelp();
        return ret;
    }
    auto options = parser.getOptions();

    return options;
} //  end func parsing_programm_options()

void show_usage(const po::options_description& desc)
{
    CONSOLE("Usage: ./datasender_to_Winnum_Postgresql --[option]");
    CONSOLE("show help: ");
    CONSOLE("Usage: ./datasender_to_Winnum_Postgresql --help");
    CONSOLE("send data to Winnum: ");
    CONSOLE("Usage: ./datasender_to_Winnum_Postgresql --Winnum=1 --nameRB=RBName --nameSegment=segment_0 --work_mode=Infrastructure ");
    CONSOLE("send data to DB: ");
    CONSOLE("Usage: ./datasender_to_Winnum_Postgresql --DB=1 --nameRB=RBName --nameSegment=segment_0 --work_mode=Infrastructure ");
    CONSOLE("%s", desc);
}

} // end namespace tmk::program_options
