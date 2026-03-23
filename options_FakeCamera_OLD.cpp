#include <client_FakeCamera/netClient_option.h>


#include <iostream>
#include <chrono>

#include <fmt/core.h>
#include <fmt/printf.h>
#include <fmt/color.h>   // color 
#include <fmt/chrono.h>



namespace po = boost::program_options;


namespace tmk::program_options_client_IC
{

int parsing_programm_options(  int argc
                                 , char* argv[]
                                 , std::string& ip_server
                                 , int& listen_port
                                 , std::string& path
                                 , MODE_CLIENT_IMAGECAPTURE& mode
                                 , size_t&  t_time_period
                                 , size_t& t_number_imagesPerObject)
{
    ERRORS_CLIENT result = ERRORS_NOT_UNKNOWN;  // errors not unknown, not setted
    mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD;
    ip_server   = "";
    listen_port = 0;
    path        = "";
    std::string mode_limits   = "";  // endless - endless read files in ring, list  - read only files in the list of files, object - read images in the list of files
    t_time_period = 0;               // how many time for 1 object, before start next object
    t_number_imagesPerObject  = 0 ;  // how many images in one portion for 1 object
    Data_Regex data_regex;

    po::options_description desc("All options");

    desc.add_options()
    ( "ip_server", po::value<std::string>(),    "ip address of server"                                                     )
    ( "port",      po::value<size_t>(),         "number of listen port"                                                    )
    ( "path",      po::value<std::string>(),    "path for load images from folder on hdd for tramsmitt"                    )
    ( "looping",   po::value<MODE_CLIENT_IMAGECAPTURE>(&mode),  "get images from hdd in mode endless, only from list of images in folder, for complite object with images every time , get images from camera, --looping=endless or --looping=list or --looping=object, --looping=camera (not implement)")
    
    // period в ms s , по умолчанию если не задано то это миллисекунды, если указан то секунды
    //( "time",      po::value<size_t>(),         "time for one portion time=40 - it's for time 40 sec "                     )
    ( "time",      po::value<Data_Regex>(&data_regex),  "time in milliseconds or secunds for one portion time=40s - it's for time 40 sec, time=4007, its  4007 ms, time=5897ms, it's 5897ms"                     )
    ( "portion",   po::value<size_t>(),         "images per one portion portion=800 - it's 800 images per one portion "    )
    //( "cameraID",  po::value<size_t>(),         "images per one portion portion=800 - it's 800 images per one portion "    )
    ( "help",                                   "show help message"                                                        );

    po::variables_map vm;
    // parsing and store values for args
    // po::store( po::parse_command_line(argc, argv, desc), vm);
    po::store(po::command_line_parser(argc, argv).options(desc).allow_unregistered().run(), vm);
    // this func is call after parsing
    po::notify(vm);


    // !!!!! Temporary for Debug after using delete this line!!! : mode = tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM; !!!
    //-----------------  DEBUG DELETE IT -----------------------
    // mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD;
    // mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_ENDLESS;
    // mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_CAMERA;
    // mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION;
    
      //mode        = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD;
    
    mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION;
    // mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_ENDLESS;
    ip_server   = "127.0.0.1";
    listen_port = 60000;
    path        = "/home/vadim/img_client";
    result      = ERROR_OK;
    t_time_period = 3000;
    t_number_imagesPerObject = 5;
    return result;
    
    
    //-----------------  DEBUG DELETE IT -----------------------

    // if nothing wasn't choose
    bool isOpt_modeHDD         = vm.count("looping");
    // bool isOpt_port            = vm.count("port");
    // bool isOpt_ip_server       = vm.count("ip_server");
    bool isOpt_path            = vm.count("path");
    bool isOpt_help            = vm.count("help");
    bool isOpt_time            = vm.count("time");
    bool isOpt_portion         = vm.count("portion");

    if (
         (vm.size() == 0)             ||
         (
             (isOpt_modeHDD     == false )      &&
             (isOpt_help        == false )
         )   
       )
    {
        fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nnow i'm will terminate server ");
        std::cout << "\nSelect mode what source will use hdd (also need define path for files) or camera" <<std::endl;
        show_usage(desc);
        result = ERROR_GENERAL;
        return result;
    }


    switch(mode)
    {
        case MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD:            {mode_limits = "list";       break;}
        case MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_ENDLESS:    {mode_limits = "endless";    break;}
        case MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION: {mode_limits = "object";     break;}
        case MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_CAMERA:         {mode_limits = "camera";     break;}
        case MODE_CLIENT_IMAGECAPTURE::MODE_INVALID:                      {mode_limits = "invalid limit";    break;}
        default:                                                          {mode_limits = "no choosen limit"; break;}
    }



    if(vm.count("help"))
    {
        show_usage(desc);
        result = ERROR_GENERAL;
        return result;
    }


     if(vm.count("port") && vm.count("ip_server") )
    {
        ip_server   = vm["ip_server"].as<std::string>();
        listen_port = vm["port"].as<size_t>();
        fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nWe will use ip server:  {} and port: {}", ip_server, listen_port);
        
        
        if(vm.count("looping") && vm.count("path"))
        {
            path = vm["path"].as<std::string>();
            //mode_limits = vm["looping"].as<std::string>();
            // --- parse option OBJECT
            if (mode == MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION)
            {
                if (vm.count("time")) {
                    t_time_period = data_regex.get_milliseconds();
                    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\n [WARNING] Your control time for object: {})", t_time_period);
                } else {
                    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nYou don't pointed how many seconds will take one object");
                }
                if (vm.count("portion")) {
                    t_number_imagesPerObject = vm["portion"].as<size_t>();
                } else {
                    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nYou don't pointed how many images will in one object");
                }
            }
          
            fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nWe will save images from HDD, from dir: {} , in limits: {}", path, mode_limits);
            result = ERROR_OK;
            return result;
        } else {
            fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nDefine path, where we'll get the images for sending in stream, path=???");
            result = ERROR_GENERAL;
            return result;
        }


         // --- parse option OBJECT,  ---
        if (mode == MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION )
        {
            if (isOpt_time == false)
            {
              fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nYou should to define time, time=??? ");
            }
            if (isOpt_portion == false)
            {
              fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nYou should to define how many images will in object, portion=???");
            }
            if (isOpt_path == false)
            {
              fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nYou should to define path to folder with images, path=???");
            }
            result = ERROR_GENERAL;
            return result;
        }


        if(isOpt_modeHDD == false)
        {
            // std::cout << "\nPlease select mode for server " << server_name ;
            fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nPlease select looping mode for client source of images --looping=??? ( samples: --looping=endless, or --looping=list or --looping=object or looping=camera )");
            result = ERROR_GENERAL;
            return result;
        }

        if(isOpt_modeHDD == true && isOpt_path == false)
        {
            fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nPlease select path for hdd");
        }

        result = ERROR_GENERAL;
        return result;

        if (mode == MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_CAMERA)
        {
            fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\noption looping=camera not implement!");
            result = ERROR_GENERAL;
            return result;
        }
    }
    else {
            fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nPlease select port for listen and ip_server");
            show_usage(desc);
    }


    return result;
 
} // end func:  parsing_programm_options()




void show_usage(const po::options_description& desc)
{
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nUsage: ./client_FakeCamera --[option]");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\n");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: use as client which send endless images on server with ip 127.0.0.1 on port 60000");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: and get images from hdd from folder in path: /home/user/pic");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample: ./client_FakeCamera --ip_server=127.0.0.1 --port=60000 --looping=endless --path=/home/user/pic");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\n");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: use as client which send list of images on server with ip 127.0.0.1 on port 60000");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: and get images from hdd from folder in path: /home/user/pic");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample: ./client_FakeCamera --ip_server=127.0.0.1 --port=60000 --looping=list --path=/home/user/pic");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\n");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: use as client which send images (458 images per 47 seconds)  describe object (pipe, mandrel, billet)");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: from list on server with ip 127.0.0.1 on port 60000 ");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: and get images from hdd from folder in path: /home/user/pic");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample: ./client_FakeCamera --ip_server=127.0.0.1 --port=60000 --looping=object --portion=458 --time=47 --path=/home/user/pic");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\n");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: use as client which send list of images on server with ip 127.0.0.1 on port 60000");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nTarget: and get images from camera");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample: ./client_FakeCamera --ip_server=127.0.0.1 --port=60000 --looping=camera");

    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\ntarget: example on vadim comp");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\nSample:    ./client_FakeCamera --ip_server=127.0.0.1 --port=60000 --looping=endless --path=/home/vadim/data_tmp");
    fmt::print(fg(fmt::color::dark_green) | fmt::emphasis::bold,"\n");

    //std::cout << "\nUsage: ./server_ImageCapture --[option]";
    std::cout << std::endl << desc << std::endl;
}



// for getting MODE_CLIENT_IMAGECAPTURE from stream
std::istream& operator>>(std::istream& stream, MODE_CLIENT_IMAGECAPTURE& imageCapture_mode) 
{
    std::string in_value;
    stream >> in_value;
    if (in_value == "endless")
    {
        imageCapture_mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_ENDLESS;
    }
    else if (in_value == "list")
    {
        imageCapture_mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD;
    }
    else if (in_value == "object")
    {
        imageCapture_mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION;
    }
    // --- not implement yet---
    else if (in_value == "camera")
    {
        imageCapture_mode = MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_CAMERA;
    }
    else 
    {
        imageCapture_mode = MODE_CLIENT_IMAGECAPTURE::MODE_INVALID;
    }

    return stream;
}  // end operator>> for enum [MODE_CLIENT_IMAGECAPTURE]




// for getting Data_Regex from stream
std::istream& operator>>(std::istream& stream, Data_Regex& dataRegex_time_period) 
{
    std::string in_value;
    stream >> in_value;
    Data_Regex data_regex(in_value);
    dataRegex_time_period = (std::move(data_regex));
    return stream;
}   // end operator>> for struct [Data_Regex]


} // end namespace tmk::program_options_client_IC
