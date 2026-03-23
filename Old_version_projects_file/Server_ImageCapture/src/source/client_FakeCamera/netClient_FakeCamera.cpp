//----------------------------------------------------------------
// DELETE this file from repository: netClient_FakeCamera.cpp  !!!
// this is inheritance from v2/demo
//---------------------------------------------------------------
#define NOMINMAX
#include <client_FakeCamera/netClient_FakeCamera.h>
#include <client_FakeCamera/netData_Regex.h>   // struct for parsing number as [Number]ms or [Number]s
#include <storage/image_types.h>
#include <storage/service_pack.h>
#include <algorithm>
#include <storage/ImageInfoExtension.h>

//--- for reading config section in config.json ---
#include <libcommon/meta_info.h>
#include <libcommon/config_factory.h>
#include <libcommon/configurator.h>
#include <libcommon/config_exceptions.h>
// #include <libcommon/PipelineConfig.h>
#include <libcommon/FakeCameraConfig.h>
// #include <libcommon/ServerSettings.h>
// #include <libcommon/DBconnection_Config.h>
// #include <libcommon/WinnumConnection_Config.h>
// #include <libcommon/SQLiteConnection_Config.h>
// #include <libcommon/SaverSQLiteDB_Config.h>
// #include <libcommon/ServerImageCaptureConfig.h>



#include <common_files/netCommon.h>

#include <libcommon/tmk_assert.h>
#include <fmt/core.h>
#include <fmt/color.h>   // for color output


#include <chrono>
#include <thread>
#include <internalTrace.h>
#include <cstring>

namespace tp   = tmk::program_options_client_IC;
namespace tnet = tmk::net_space;


namespace tmk::net_space 
{


Client_FakeCamera::Client_FakeCamera(tmk::program_options_client_IC::FakeCameraOptions options)
                                        : _sock(_io_service), _options(options)
{


    // init some members of class FakeCamera
    _client_name = std::string();
    _active  = true;
    _endless = false;
    _mode = tmk::program_options_client_IC::MODE_CLIENT_IMAGECAPTURE::NO_MODE;
    _packet_count = 0;

 
    // --- get options from config , default from file "config.json" ---
    namespace tmk_config = tmk::common::configuration;
    tmk::common::configuration::Configuration::Load(_options.getConfigFile()); 
    tmk_config::FakeCameraConfig  loadedFakeCamera;
    

    // if FakeCameraConfigName not filled in command line
    if (_options.fakeCameraConfigName.empty())
    {
        
        loadedFakeCamera = static_cast<const tmk_config::FakeCameraConfig&>(tmk_config::Configuration::Instance().getByTag(tmk_config::FakeCameraConfig::configType));
    }
    else {
        // options.fakeCameraConfigName = loadedFakeCamera.FakeCameraConfigName();
        loadedFakeCamera = static_cast<const tmk_config::FakeCameraConfig&>(tmk_config::Configuration::Instance().getByTag(tmk_config::FakeCameraConfig::configType, options.fakeCameraConfigName));
    }

    


    // --- fill members of class FakeCamera from command line 
    //     and if this variable is absent in command line, 
    //     then will taken from config file 
    

    if (_options.ip_server.empty())
    {
        _options.ip_server = loadedFakeCamera.getListeningAddress();
    }

    if (_options.port == 0)
    {
        _options.port = loadedFakeCamera.getPort();
    }

    if (_options.path.empty())
    {
        _options.path = loadedFakeCamera.getImagesPath();
    }
    
    if (_options.looping == tmk::program_options_client_IC::MODE_CLIENT_IMAGECAPTURE::NO_MODE)
    {
        _options.looping = loadedFakeCamera.get_mode_looping();
    }

    if (_options.time.get_milliseconds() == 0)
    {
        _options.time = tmk::program_options_client_IC::Data_Regex(loadedFakeCamera.get_time());
    }

    if (_options.portion == 0)
    {
        _options.portion = loadedFakeCamera.get_portion();
    }

    if (_options.cameraID == 0)
    {
        _options.cameraID = loadedFakeCamera.get_cameraID();
    }

    if (_options.height == 0)
    {
        _options.height = loadedFakeCamera.get_height();
    }

    if (_options.width == 0)
    {
        _options.width = loadedFakeCamera.get_width();
    }

    if (_options.pixelFormat == tmk::types::PixelFormat::NoFormat)
    {
        _options.pixelFormat = tmk::types::ImageInfo::String2PixelFormat(loadedFakeCamera.get_pixel_format());
    }

    if (_options.bits_per_pixel == 0)
    {
        _options.bits_per_pixel = loadedFakeCamera.get_bits_per_pixel();
    }
    
    if (_options.channels == 0)
    {
        _options.channels = loadedFakeCamera.get_channels();
    }
    
    if (_client_name.empty()) 
    {
        _client_name = _options.client_name;
    } else {
        _client_name = loadedFakeCamera.get_clientName();
    }



    // --- case 2
    // _client_name = (_client_name.is_empty())? _options.client_name : loadedFakeCamera.get_clientName();


    // --- set some variables by work mode of programm ---
    switch(_options.looping){
        case tmk::program_options_client_IC::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_ENDLESS: 
        {
            _endless = true;
            break;
        }
        case tmk::program_options_client_IC::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION:
        {
            _endless = true;
            break;
        }
        default:
        {
            _endless = false;
            break;
        }
    }

    boost::asio::ip::tcp::endpoint _endpoint( boost::asio::ip::address::from_string(_options.ip_server.c_str()), _options.port);
    _sock.connect(_endpoint, _errorcode);
    if ( _options.looping == tp::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_ENDLESS    ||
         _options.looping == tp::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION)
    {
      _endless = true;
    }

    // start process in the depending by _mode
    switch (_options.looping)
    {
        case tp::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_ENDLESS:    {process_net_operation_endless(); break;}
        case tp::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD:            {process_net_operation_endless(); break;}
        case tp::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION: {process_net_operation_object();  break;}
        case tp::MODE_CLIENT_IMAGECAPTURE::NO_MODE:                           {fmt::print(fg(fmt::color::green) | fmt::emphasis::bold,"\n[CLIENT]  you don't set the mode for client "); break;}
        default: { fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT]  you don't set the mode for client "); break;}
    }

} // end constructor Client_FakeCamera(3 args)


//--- getter ---
const std::string& Client_FakeCamera::get_client_name() const
{
    return _client_name;
}


const bool Client_FakeCamera::get_active() const 
{
    return _active;
}


//--- setter ---
void Client_FakeCamera::set_client_name(const std::string& t_client_name)
{
    _client_name = t_client_name;
}



// process net operation(), send - recieve data to/from service, work for mode: object 
void Client_FakeCamera::process_net_operation_object() 
{
    get_filelist();
    //size_t  _options.time;                         // period in secunds for 1 object (pipe, example : 40 sec, 7 sec ...)
    //size_t  _options.portion;                      // how many images should be send for describe 1 object
    // std::chrono::duration<double, std::milli> time_sendPackageImages;      // time which was spended for sending image
    // double time_toWait                                                = 0; // time which we should  to wait between images
    double time_wholePackage = boost::numeric_cast<double>(_options.time.get_milliseconds()) / boost::numeric_cast<double>(_options.portion/*_number_imagesPerObject */); // how much time for one package
    auto duration_wholePackage = tmk::net_space::double_to_millisecondsChrono(time_wholePackage); // how much time for one package
        while (_active)
        {
         
            //VERBOSE_CPULOAD  _timer.Start();
            while(_packet_count <_options.portion )
            {
             
                // make time point for 
                auto start = std::chrono::high_resolution_clock::now();
                // --- send one package consists: header + body ---
                send_package();
                auto end = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double, std::milli> duration_sendPackageImages = end-start; // time which was spended for sending image
                
                std::chrono::duration duration_toWait =  duration_wholePackage - duration_sendPackageImages;
                size_t time_in_ms = duration_toWait.count(); // - epsilon_for_commands;
                std::this_thread::sleep_for((std::chrono::milliseconds(time_in_ms) ));
              
            }


            // --- start new round ---
            if (_packet_count == _options.portion /*_number_imagesPerObject*/)
            {
                TRACE(INFO,"Completed object");
                _packet_count = 0;  // reset counter of images
            }
           
           //  time_sendPackageImages = _timer.getRealTimeSeconds();  // find how many times we use for sending images on Server
        }  // end while(active)
}


// send header + body
void Client_FakeCamera::send_package()
{
    // get_picture(_packet, _filename_list, _filesize_list, _endless, _packet_count);
    //FIXME whta should i do when _packet_count == _filename_list.size() ?
    get_picture(_packet, _endless, _packet_count);
    ++_packet_count;
    CONSOLE("[CLIENT] Send picture: %zu", _packet_count);
    

    //VERBOSE fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT] 1. Send header: ");
    // send header to server
    size_t header_size = _packet.get_sizeHeader(); // size of header in bytes
    size_t body_size;                              // size of body in bytes
    size_t length_msg;                             // how much bytes was sended to server
    size_t reply_length;                           // how much bytes was recieved from the server
    size_t reply_server;                           // reply from server how many bytes get server from last package
    tnet::netConverter_size8bytes convert;         // converter number with order host to net and back (big endian <-> little endian) 

    send_header(length_msg, reply_length, reply_server, header_size, convert);
    //--- now try to send body of packet ---
    // --- we should what he know future size of body ---
    if (reply_server == header_size) {
        // --- send body ---
        send_body(length_msg, reply_length, reply_server, body_size, convert);
    } 
}

void Client_FakeCamera::process_net_operation_endless()
{
    double time_wholePackage = boost::numeric_cast<double>(_options.time.get_milliseconds()) / boost::numeric_cast<double>(_options.portion/*_number_imagesPerObject */); // how much time for one package
    auto duration_wholePackage = tmk::net_space::double_to_millisecondsChrono(time_wholePackage); // how much time for one package
    get_filelist();
    _timer.Start();
    while (_active)
    {
        if(_vec_filedata.size()>0) {
         // --- send package consists: header + body ---
            auto startTime = std::chrono::high_resolution_clock::now();         
            auto timeToWaitTo = startTime + duration_wholePackage;
            send_package();
            std::this_thread::sleep_until(timeToWaitTo);
        } // end if(filename_list.size()>0)
        else {
            _timer.Stop();
            _timer.show();
            _active = false;
            fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT] Off. Pictures is ended");
        }
    }  // end while(active)
} // end func process_net_operation_endless()




void Client_FakeCamera::send_header(
                                      size_t& length_msg,
                                      size_t& reply_length,
                                      size_t& reply_server,
                                      size_t& header_size,
                                      tnet::netConverter_size8bytes& convert
                                    ) 
{
    length_msg = boost::asio::write(_sock, boost::asio::buffer( &_packet.get_header(), header_size));
    //VERBOSE fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT] write {} bytes : ", length_msg);
    
    // size_t reply;
    size_t size_reply = sizeof(size_t);
    // char reply[max_length];
    // --- read answer ---
    reply_length = boost::asio::read(_sock, boost::asio::buffer( convert.buf, size_reply));
    //VERBOSE fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT] Reply in fact have {} bytes", reply_length);
    reply_server = tnet::netToHost_8bytes(convert.size);
    //VERBOSE fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT] Reply is: server got {} bytes\n", reply_server);
    
} // end func send_header()

void Client_FakeCamera::send_body(
                                     size_t& length_msg,
                                     size_t& reply_length,
                                     size_t& reply_server,
                                     size_t& body_size,
                                     tnet::netConverter_size8bytes& convert
                                 ) 
{
    body_size = _packet.get_sizeBody();
    length_msg = boost::asio::write(_sock, boost::asio::buffer( _packet.get_body().data(), body_size));
    //--- ---
    size_t size_reply = sizeof(size_t);
    // --- read answer ---
    reply_length = boost::asio::read(_sock, boost::asio::buffer( convert.buf, size_reply));
    reply_server = tnet::netToHost_8bytes(convert.size);
} // end func: send_body()


// filename - hold result of the function - list of file in the pointed dir in myPath
// filesize - hold sizes of the files in this dir
// const std::filesystem::path& myPath - path to the directory, example:  fs::path myPath = "../cmake/modules";
// void tn::Client_FakeCamera::get_filelist (std::vector<std::string>& filename, std::vector<size_t>& filesize,  const std::filesystem::path& myPath ) 
void Client_FakeCamera::get_filelist () 
{
    // now we go over pointed folder
    for (std::filesystem::directory_entry entry : std::filesystem::directory_iterator(_options.path)) {
        _vec_filedata.push_back (std::make_pair(entry.path().string(), entry.file_size()));
    }
    //--- now sort vector for alphabet order ---------
    std::sort(_vec_filedata.begin(), _vec_filedata.end(), [](auto &left, auto &right){return left.first < right.first;});
    

}


// void tn::Client_FakeCamera::delete_extraElementsInList(std::vector<std::string>& filename_list, std::vector<size_t>& filesize_list) {
void Client_FakeCamera::delete_extraElementsInList()
{
    if (_mode == tmk::program_options_client_IC::MODE_CLIENT_IMAGECAPTURE::MODE_GETIMAGE_FROM_HDD_BY_PORTION) {
        //--- delete extra images from filename_list and filesize_list in the end
        if (_vec_filedata.size() > _options.portion /*_number_imagesPerObject*/) {
            // now del extra elem in vectors:
            _vec_filedata.erase(_vec_filedata.begin() + _options.portion, /* _number_imagesPerObject,*/ (_vec_filedata.end() ));
            
        }
    }
}


// get picture, if endless == true then list will like ring with out end
// void tn::Client_FakeCamera::get_picture(tnet::DataPacket& packet, std::vector<std::string>& filename_list, std::vector<size_t>& filesize_list, bool endless, const size_t& countImage)
void Client_FakeCamera::get_picture( 
                                      tnet::DataPacket& packet,
                                      bool endless,
                                      const size_t& countImage
                                   )
{
    delete_extraElementsInList();
    
    if (endless) {

        // load first file from the list of files
        auto& [filename,filesize] = _vec_filedata.at(countImage % _vec_filedata.size());
        [[maybe_unused]] bool result = load_file_byOpenCV(  filename,
                                                            filesize,
                                                            packet);
        
    }

    // --- if list have end --- _mode == list
    else {

        if (_vec_filedata.size() > countImage) {

            auto& [filename, filesize] = _vec_filedata.at(countImage);
            [[maybe_unused]] bool result = load_file_byOpenCV( filename,
                                                               filesize,
                                                               packet);
        } else 
        {
             // end work 
            _active = false;
        }


    }
} // end func: get_picture




// get picture, if endless == true then list will like ring without end
//void Client_FakeCamera::get_picture_asObject(tnet::DataPacket& packet, const size_t& countImage)
//{
//
//    //--- delete extra images from filename_list and filesize_list in the end
//    // size_t number_extra_elements = 0;  // don't use
//    if (_vec_filedata.size() >_options.portion /* _number_imagesPerObject */) {
//        // number_extra_elements = filename_list.size() - _number_imagesPerObject; // don't use
//        // now del extra elements in vectors:
//        _vec_filedata.erase( _vec_filedata.begin() + _options.portion /* _number_imagesPerObject*/, _vec_filedata.end() );
//    }
//
//    // load first file from the list of files
//    auto it_item = std::begin(_vec_filedata);
//    
//    // make normal value in term [0... filename_list.size()-1]
//    size_t normal_countImage;
//    // size_t size_list = filename_list.size() - 1;
//    size_t filename_list_size = _vec_filedata.size();
//    if (countImage == 0) {
//        normal_countImage = 0;
//    }
//    else {
//        normal_countImage = countImage%filename_list_size;
//    }
//
//    auto it_item_cur = it_item + normal_countImage;
//    //auto it_size_cur = it_size + normal_countImage;
//
//    std::string filename = it_item_cur->first;
//    size_t      filesize = it_item_cur->second;
//
//    load_file(filename, filesize, packet);
//
//} // end func: get_picture



void Client_FakeCamera::show_list() 
{
    CONSOLE("\n listing of files:");
    for (const auto& item : _vec_filedata) 
    {
        CONSOLE("\nfile: %s", item.first);
    }

}





void Client_FakeCamera::parse_file_extension(bool& result_func, std::string& extension,  const std::string& filename)
{

    namespace fs = std::filesystem;

    // init start variables
    result_func = false;
    extension = "";
    
    // get extension from the filename
    extension = fs::path(filename).extension();
    // move all symbols in extension_anyRegistr in lowcase
    std::transform(extension.begin(), extension.end(), extension.begin(), tolower);
    
    // case "."
    if (extension.size() == 1 ) {
        result_func = false; extension = "";
    }
    if (extension.size() > 1 ) {
        result_func = true;
    }
}

void Client_FakeCamera::set_frameHeader(  ImageHeader& imageHeader,
                                          tmk::capture::FrameHeader& frameHeader,
                                          const uint32_t t_cameraID,
                                          const uint64_t t_frameId,
                                          const uint64_t t_payload_size
                                       )
{
    tmk::TimeT  current_time  = tmk::system_clock::now();
    // define data for record in 
    [[maybe_unused]]const auto now_ns = std::chrono::time_point_cast<std::chrono::nanoseconds>(current_time);
    

    // frameHeader.timestamp     = tmk::service_func::convertTimePoint_toUINT64_t(now_ns);
    frameHeader.timestamp     = tmk::service_func::getTimestamp_nanos();
    frameHeader.width         = imageHeader._width;
    frameHeader.height        = imageHeader._height;
    frameHeader.nominalPayloadSize = t_payload_size;
    frameHeader.isIncomplete  = false;
    // tmk::saver_SQLite::UsedGenTLPixelFormats ImageInfoExtension::CreateFromFrameHeader(const tmk::types::PixelFormat& pf)
    frameHeader.pixelFormat   = static_cast<uint64_t>(tmk::saver_SQLite::ImageInfoExtension::convert_toPixelFormatFrameHeader(imageHeader._pixelFormat));
    frameHeader.pixelFormatNS = frameHeader.pixelFormat;
    frameHeader.cameraId      = _options.cameraID;
    frameHeader.frameId       = t_frameId;
    frameHeader.payload_size  = t_payload_size; 


} // end func set_frameHeader;


bool Client_FakeCamera::load_file_byOpenCV(const std::string& filename, size_t& filesize, tnet::DataPacket& packet) 
{
    namespace sf = tmk::service_func;
    bool res = true;

    try{
        //--- try read header ---

        
        // make info about image
        tnet::ImageHeader t_imageHeader;
        
        
        
        // tmk::types::ImageInfo imageInfo;
        

        bool result_func = false;
        std::string extension = "";
        // here we get extension of file example: extension =".png"
        parse_file_extension(result_func, extension, filename);

        // opencv use mode BGR
        // check what this file is not png, (jxr, hdp, wdp (jpegxr)), bmp, tiff,tga, webp, jpg/jpeg, ppm, pgm, pbm
        [[maybe_unused]]tmk::types::TYPE_EXTENSION type_file = sf::converExtensionFile_toEnumTypeFile(extension);

        cv::Mat image;

        if ( (result_func == false)                                 ||
             (type_file == tmk::types::TYPE_EXTENSION::RAW) ||
             (type_file == tmk::types::TYPE_EXTENSION::DAT) ||
             (type_file == tmk::types::TYPE_EXTENSION::BIN)
           )
        {

            t_imageHeader._width    = _options.width; 
            t_imageHeader._height   = _options.height;
            t_imageHeader._channels = _options.channels;
            t_imageHeader._pixelFormat = _options.pixelFormat;
            t_imageHeader._bits_per_channel = _options.bits_per_pixel / _options.channels;
            t_imageHeader._sizeBytes   = t_imageHeader.get_size();
            image=cv::Mat(cv::Size2l(t_imageHeader._width,t_imageHeader._height), CV_8U);
            auto fd= fopen(filename.c_str(),"r");
            COMMON_ASSERT(fd!=0,true,"Cant open file {0}",filename);
            FINALLY(if (fd!= 0) fclose(fd););
            fseek(fd,0,SEEK_END);
            size_t size = (size_t)ftell(fd);
            fseek(fd,0,SEEK_SET);
            [[maybe_unused]] auto fread_ret=
            fread(image.data,std::min(size,t_imageHeader._width*t_imageHeader._height),sizeof(unsigned char),fd);
        }
        else
        {
            switch(type_file)
            {
                case tmk::types::TYPE_EXTENSION::PNG:  { }
                case tmk::types::TYPE_EXTENSION::TGA:  { }
                case tmk::types::TYPE_EXTENSION::TIFF: { }
                case tmk::types::TYPE_EXTENSION::JPEG: { }
                case tmk::types::TYPE_EXTENSION::PBM:  { }
                case tmk::types::TYPE_EXTENSION::PGM:  { }
                case tmk::types::TYPE_EXTENSION::PNM:  
                {
                    image = cv::imread(filename, cv::IMREAD_UNCHANGED);
                    read_header_byOpenCV(t_imageHeader, image); 
                  
                    break;
                }
                default:  
                {
                    COMMON_ASSERT(false,true,"Unknown file format for file \"{0}\"",filename);
                }
            }
        }
        
        // --- set header ---
        // size_t header_size = sizeof(tnet::DataPacket_Header);
        // size_t fullsize = t_imageHeader._sizeBytes + header_size; // fullsize = header_size + body_size

        //packet.set_header(tnet::DataPacket_Header(tnet::PACKET_TYPE::PICTURE_RAW, fullsize, t_imageHeader));

            size_t image_RawSize = t_imageHeader._height * t_imageHeader._width * t_imageHeader._channels * (t_imageHeader._bits_per_channel/8);
            //----------------------------------------------------------
            //packet.get_body().reserve(filesize);
            [[maybe_unused]]size_t fullsize = image_RawSize + sizeof(tmk::capture::FrameHeader);  // fullsize - size of file  + size of struct tmk::capture::FrameHeader
            packet.get_body().resize(fullsize);
            t_imageHeader._sizeBytes = fullsize;
            // packet.get_body().resize(filesize);
            //auto ptr = packet.get_body().data() + sizeof(tmk::capture::FrameHeader); // make pointer with offset on 
            auto* ptr_dst = packet.get_body().data() + sizeof(tmk::capture::FrameHeader); // make pointer with offset on 
            //file.read((char*) &packet.get_body().data(), filesize);
            
            
            memcpy(ptr_dst, (char*)image.data, image_RawSize );
            
            

            // --- write data in FrameHeader, for transerving on server_ImageCapture ---
            tmk::capture::FrameHeader temp_frameHeader;
            uint32_t t_cameraID = _options.cameraID;
            uint64_t t_payload_size = filesize;
            static uint64_t t_frameId = 0;
            t_frameId = t_frameId + 1;

            set_frameHeader(   t_imageHeader,
                               temp_frameHeader,
                               t_cameraID,
                               t_frameId,
                               t_payload_size
                            );

            packet.set_header(tnet::DataPacket_Header(tnet::PACKET_TYPE::PICTURE_RAW, fullsize, t_imageHeader));

            memcpy(packet.get_body().data(), &temp_frameHeader, sizeof(temp_frameHeader) );

    }
    catch(...) 
    {
        TRACE(ERROR,"Unknown error in %s",__PRETTY_FUNCTION__);
        throw;
    }

    return res;
  
} // end func: load_file_byOpenCV()








void Client_FakeCamera::read_header_byOpenCV(tmk::net_space::ImageHeader& t_imageHeader, cv::Mat& image) 
{
    namespace tt = tmk::types;
  
    int type = image.type();
    
    switch(type)
    {
        case CV_8UC1:  {t_imageHeader._channels = 1; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::GRAY8;  break;}  // i gues what PixelFormat = PixelFormat::GRAY8
        case CV_8SC1:  {t_imageHeader._channels = 1; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::GRAY8;  break;}
        case CV_8UC2:  {t_imageHeader._channels = 2; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::GRAYALPHA16; break;} 
        case CV_8SC2:  {t_imageHeader._channels = 2; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::GRAYALPHA16; break;}
        case CV_8UC3:  {t_imageHeader._channels = 3; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::BGR24; break;} // i gues what PixelFormat = PixelFormat::BGR24 not RGB
        case CV_8SC3:  {t_imageHeader._channels = 3; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::BGR24; break;}
        case CV_8UC4:  {t_imageHeader._channels = 4; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::BGRA32; break;}
        case CV_8SC4:  {t_imageHeader._channels = 4; t_imageHeader._bits_per_channel = 8;  t_imageHeader._pixelFormat = tt::PixelFormat::BGRA32; break;}
        case CV_16UC1: {t_imageHeader._channels = 1; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::GRAY16; break;}
        case CV_16SC1: {t_imageHeader._channels = 1; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::GRAY16; break;}
        case CV_16UC2: {t_imageHeader._channels = 2; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16SC2: {t_imageHeader._channels = 2; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16UC3: {t_imageHeader._channels = 3; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16SC3: {t_imageHeader._channels = 4; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16UC4: {t_imageHeader._channels = 4; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16SC4: {t_imageHeader._channels = 4; t_imageHeader._bits_per_channel = 16; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        // case CV_32UC1: {t_imageHeader._channels = 1; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}  // is absent in OpenCV
        case CV_32SC1: {t_imageHeader._channels = 1; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        // case CV_32UC2: {t_imageHeader._channels = 2; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}  // is absent in OpenCV
        case CV_32SC2: {t_imageHeader._channels= 2; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        // case CV_32UC3: {t_imageHeader._channels = 3; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}  // is absent in OpenCV
        case CV_32SC3: {t_imageHeader._channels = 3; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        // case CV_32UC4: {t_imageHeader._channels= 4; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}  // is absent in OpenCV
        case CV_32SC4: {t_imageHeader._channels = 4; t_imageHeader._bits_per_channel = 32; t_imageHeader._pixelFormat = tt::PixelFormat::NoFormat; break;}
        default: { fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT] type of image in not set, out of range of types"); break;}
    }
        t_imageHeader._width    = image.cols; 
        t_imageHeader._height   = image.rows;

}



void Client_FakeCamera::read_header_byOpenCV(tmk::types::ImageInfo& imageInfo, cv::Mat& image)
{
    namespace tt = tmk::types;
    imageInfo.height = image.rows;
    imageInfo.width  = image.cols;
    
    int type = image.type();

    switch(type)
    {
        case CV_8UC1:  {imageInfo.channels = 1; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::GRAY8;  break;}  // i gues what PixelFormat = PixelFormat::GRAY8
        case CV_8SC1:  {imageInfo.channels = 1; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::GRAY8;  break;}
        case CV_8UC2:  {imageInfo.channels = 2; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::GRAYALPHA16; break;} 
        case CV_8SC2:  {imageInfo.channels = 2; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::GRAYALPHA16; break;}
        case CV_8UC3:  {imageInfo.channels = 3; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::BGR24; break;} // i gues what PixelFormat = PixelFormat::BGR24 not RGB
        case CV_8SC3:  {imageInfo.channels = 3; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::BGR24; break;}
        case CV_8UC4:  {imageInfo.channels = 4; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::BGRA32; break;}
        case CV_8SC4:  {imageInfo.channels = 4; imageInfo.bit_depth = 8;  imageInfo.pixelFormat = tt::PixelFormat::BGRA32; break;}
        case CV_16UC1: {imageInfo.channels = 1; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::GRAY16; break;}
        case CV_16SC1: {imageInfo.channels = 1; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::GRAY16; break;}
        case CV_16UC2: {imageInfo.channels = 2; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16SC2: {imageInfo.channels = 2; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16UC3: {imageInfo.channels = 3; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16SC3: {imageInfo.channels = 4; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16UC4: {imageInfo.channels = 4; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::NoFormat; break;}
        case CV_16SC4: {imageInfo.channels = 4; imageInfo.bit_depth = 16; imageInfo.pixelFormat = tt::PixelFormat::NoFormat; break;}
        // case CV_32UC1: {imageInfo.channels = 1; imageInfo.bit_depth = 32; break;}  // is absent in OpenCV
        case CV_32SC1: {imageInfo.channels = 1; imageInfo.bit_depth = 32; break;}
        // case CV_32UC2: {imageInfo.channels = 2; imageInfo.bit_depth = 32; break;}  // is absent in OpenCV
        case CV_32SC2: {imageInfo.channels = 2; imageInfo.bit_depth = 32; break;}
        // case CV_32UC3: {imageInfo.channels = 3; imageInfo.bit_depth = 32; break;}  // is absent in OpenCV
        case CV_32SC3: {imageInfo.channels = 3; imageInfo.bit_depth = 32; break;}
        // case CV_32UC4: {imageInfo.channels = 4; imageInfo.bit_depth = 32; break;}  // is absent in OpenCV
        case CV_32SC4: {imageInfo.channels = 4; imageInfo.bit_depth = 32; break;}
        default: { fmt::print(fg(fmt::color::green) | fmt::emphasis::bold, "\n[CLIENT] type of image in not set, out of range of types"); break;}
    }

}



}  // end namespace tmk::net_space 