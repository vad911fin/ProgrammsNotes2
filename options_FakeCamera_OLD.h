//------------------------------------------------------------------------------
//  Created     : 27.09.2021
//  Author      : Vadim Yarmushov, ...
//  ver         : 0.0.1
//  Description : netClient_option.h - processing command-line options 
//  to get options of enviroment of Client
//
//
//------------------------------------------------------------------------------

#pragma once

#ifndef TMK_CLIENT_SIC_OPTIONS_H
#define TMK_CLIENT_SIC_OPTIONS_H

#include <client_FakeCamera/netData_Regex.h>   // struct for parsing number as [Number]ms or [Number]s
#include <boost/program_options.hpp>



namespace tmk::program_options_client_IC
{

// ERROR_OK          - all ok
// ERROR_GENERAL     - something bad 
// ERORR_NONE_DEFINE - not unknown mode
enum ERRORS_CLIENT : int {  ERRORS_NOT_UNKNOWN = -1
                          , ERROR_OK
                          , ERROR_GENERAL
                         };

// NO_MODE                           - mode not set
// MODE_INVALID                      - was choosen wrong mode
// MODE_GETIMAGE_FROM_CAMERA         - mode get image from camera, not implement yet, because this prog will use with one source from folder on hdd
// MODE_GETIMAGE_FROM_HDD_ENDLESS    - endless cicle of working client and  endless getting images from the folder from hdd
// MODE_GETIMAGE_FROM_HDD            - getting images from the folder from hdd - only one time all files in the folder
// MODE_GETIMAGE_FROM_HDD_BY_PORTION - emulate getting objects picture - some quantity of images for some period (example 40 images per 20 seconds) in endless loop
enum MODE_CLIENT_IMAGECAPTURE  {  NO_MODE
                                , MODE_INVALID
                                , MODE_GETIMAGE_FROM_CAMERA
                                , MODE_GETIMAGE_FROM_HDD
                                , MODE_GETIMAGE_FROM_HDD_ENDLESS
                                , MODE_GETIMAGE_FROM_HDD_BY_PORTION};

// return 0 if all OK,
// or > 0  if something wrong
// ip_server   - ip adress of the Image_Capture server, example: std::string ip_server =  "127.0.0.1";  or "192.168.0.1" or other ...
// listen_port - port which will listen server 
// path        - path from where will taken samples images
// mode        - client will take images from path HDD(MODE_GETIMAGE_FROM_HDD) or from camera (MODE_GETIMAGE_FROM_CAMERA - not implement)
//               MODE_GETIMAGE_FROM_HDD_ENDLESS  - endless load images from pointed folder in ring mode (if in folder will 3 picture, they will sending  in the endless cicle)
//               MODE_GETIMAGE_FROM_HDD          - load all images from pointed folder(if in folder only 3 picture, will send only 3 picture, and then client will stopped)
//               MODE_GETIMAGE_FROM_HDD_BY_PORTION - send only some images from list of images in one time until not  
// t_time_period            - period in milliseconds for 1 object (pipe, example : 40058 ms = 40,058 sec, 7047 ms  = 7.047 ms...)
// t_number_imagesPerObject - how many images should be send for describe 1 object
int parsing_programm_options(   int argc
                              , char* argv[]
                              , std::string& ip_server
                              , int& listen_port
                              , std::string& path
                              , MODE_CLIENT_IMAGECAPTURE& mode
                              , size_t&  t_time_period
                              , size_t& t_number_imagesPerObject);

void show_usage(const boost::program_options::options_description& desc);

// for getting MODE_CLIENT_IMAGECAPTURE from stream
std::istream& operator>>(  std::istream& stream
                         , MODE_CLIENT_IMAGECAPTURE& imageCapture_mode);

// for getting Data_Regex from stream
std::istream& operator>>(std::istream& stream, Data_Regex& dataRegex_time_period);

}  // end namespace tmk::program_options_server_IC


#endif // end TMK_CLIENT_SIC_OPTIONS_H



