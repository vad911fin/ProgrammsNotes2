
// pSrc -> pDst (Raw)
int ReaderJPEGXR::decode(tmk::types::ImageInfo& imageInfo, unsigned char* pSrc_JPEGXR, unsigned long Src_JPEGXR_size, unsigned char*& pDst_Raw, unsigned long& Dst_Raw_size)
{
    unsigned char* pAllocated = nullptr;
    int result_err = -1;
    try
    {
        int result = 0;
        if(pDst_Raw == nullptr || Dst_Raw_size < Src_JPEGXR_size)
        {
            pAllocated = new unsigned char[Src_JPEGXR_size];
        }

        size_t buffer_out_compressed_size_current = Src_JPEGXR_size;
        [[maybe_unused]] 

        int result_err = decode_inMemory( imageInfo,
                                          pSrc_JPEGXR,
                                          Src_JPEGXR_size,
                                          pAllocated==nullptr ?  pDst_Raw: pAllocated,
                                          Dst_Raw_size
                                        );

        pDst_Raw = pAllocated == nullptr ? pDst_Raw : pAllocated;
        buffer_out_compressed_size_current = Dst_Raw_size;
        return result_err;
    }
    catch(...)
    {
        if(pAllocated != nullptr)
        {
            delete[] pAllocated;
        }
        throw;
    }

}

