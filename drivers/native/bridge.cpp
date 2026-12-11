// C ABI adapter. Network sockets belong to Python; use original vendor decoders.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <rs_driver/msg/point_cloud_msg.hpp>
#include <rs_driver/api/lidar_driver.hpp>
#include "GetLidarData_C16_v4_0.h"
#include "GetLidarData_C32_v3_0.h"
#include "GetLidarData_LS128.h"
#ifdef _WIN32
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __attribute__((visibility("default")))
#endif
namespace rs=robosense::lidar;
using Cloud=PointCloudT<PointXYZI>;
struct Bridge {
    std::mutex mutex;
    std::vector<float> latest;
    uint64_t seq=0;
    bool jumbo=false;
    std::string error;
    std::unique_ptr<rs::LidarDriver<Cloud>> rsdriver;
    // Callback lifetime must outlive decoder shutdown.
    Fun callback;
    std::unique_ptr<GetLidarData> lsdriver;
    ~Bridge() {
        if (rsdriver) {rsdriver->stop();rsdriver.reset();}
        if (lsdriver) {lsdriver->LidarStop();lsdriver.reset();}
    }
    void put(std::vector<float>& data) {
        if(data.empty())return;
        std::lock_guard<std::mutex> lock(mutex); latest.swap(data); ++seq;
    }
    static void append(std::vector<float>& out,float x,float y,float z,float i) {
        if(std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z)) {out.push_back(x);out.push_back(y);out.push_back(z);out.push_back(i);}
    }
    void start(const std::string& model) {
        if (model=="LS16"||model=="LS32"||model=="LS128") {
            if(model=="LS16")lsdriver.reset(new GetLidarData_C16_v4_0());
            else if(model=="LS32")lsdriver.reset(new GetLidarData_C32_v3_0());
            else lsdriver.reset(new GetLidarData_LS128());
            callback=[this](std::vector<MuchLidarData> points,int){
                std::vector<float> v;v.reserve(points.size()*4);
                for(auto& p:points)append(v,p.X,p.Y,p.Z,static_cast<float>(p.Intensity));put(v);
            };
            lsdriver->iDataPort=0;lsdriver->setCallbackFunction(&callback);lsdriver->LidarStar();return;
        }
        rs::LidarType type;
        if(model=="RS16")type=rs::RS16;
        else if(model=="RS32")type=rs::RS32;
        else if(model=="RSBP")type=rs::RSBP;
        else if(model=="RSHELIOS")type=rs::RSHELIOS;
        else if(model=="RSHELIOS_16P")type=rs::RSHELIOS_16P;
        else if(model=="RS80")type=rs::RS80;
        else if(model=="RS128")type=rs::RS128;
        else if(model=="RSM1")type=rs::RSM1;
        else if(model=="RSM2")type=rs::RSM2;
        else if(model=="RSEMX")type=rs::RSEMX;
        else if(model=="RSFAIRY")type=rs::RSFAIRY;
        else if(model=="RSEM4")type=rs::RSEM4;
        else if(model=="RSAIRY")type=rs::RSAIRY;
        else if(model=="RS48")type=rs::RS48;
        else if(model=="RSP48")type=rs::RSP48;
        else if(model=="RSP80")type=rs::RSP80;
        else if(model=="RSP128")type=rs::RSP128;
        else if(model=="RSM3")type=rs::RSM3;
        else if(model=="RSE1")type=rs::RSE1;
        else if(model=="RSM1_JUMBO")type=rs::RSM1_JUMBO;
        else if(model=="RSMX")type=rs::RSMX;
        else throw std::runtime_error("unsupported model");
        jumbo=(type==rs::RSM1_JUMBO);
        rsdriver.reset(new rs::LidarDriver<Cloud>());
        rs::RSDriverParam p;p.lidar_type=type;p.input_type=rs::RAW_PACKET;
        rsdriver->regExceptionCallback([this](const rs::Error& e){std::lock_guard<std::mutex> lock(mutex);error=e.toString();});
        rsdriver->regImuDataCallback([](){return std::make_shared<rs::ImuData>();}, [](const std::shared_ptr<rs::ImuData>&){});
        rsdriver->regPointCloudCallback([](){return std::make_shared<Cloud>();},[this](std::shared_ptr<Cloud> c){
            if(!c)return;std::vector<float> v;v.reserve(c->points.size()*4);
            for(auto& p:c->points)append(v,p.x,p.y,p.z,static_cast<float>(p.intensity));put(v);
        });
        if(!rsdriver->init(p)||!rsdriver->start())throw std::runtime_error("rs_driver init/start failed");
    }
};
API void* mlc_create(const char* model,char* error,int cap) {
    try {std::unique_ptr<Bridge> p(new Bridge());p->start(model?model:"");return p.release();}
    catch(const std::exception& e){if(error&&cap>0)std::snprintf(error,cap,"%s",e.what());return nullptr;}
    catch(...){if(error&&cap>0)std::snprintf(error,cap,"unknown driver error");return nullptr;}
}
API int mlc_feed(void* h,const uint8_t* data,int n) {
    if(!h||!data||n<2)return 0;
    auto* p=static_cast<Bridge*>(h);
    if(n>(p->jumbo?65507:1500))return 0;
    try {
        if(p->lsdriver){if(n<1206||n>1212)return 0;p->lsdriver->CollectionDataArrive(const_cast<uint8_t*>(data),static_cast<uint16_t>(n));}
        else if(p->rsdriver){rs::Packet pkt(static_cast<size_t>(n));std::memcpy(pkt.buf_.data(),data,n);p->rsdriver->decodePacket(pkt);}
        else return 0;
        return 1;
    }catch(...){return -1;}
}
API int mlc_read(void* h,float* out,int capacity,uint64_t* seq) {
    if(!h||!seq)return -1;
    auto* p=static_cast<Bridge*>(h);std::lock_guard<std::mutex> lock(p->mutex);
    if(*seq==p->seq)return 0;
    int n=static_cast<int>(p->latest.size()/4);
    if(n>capacity||!out)return -n;
    std::memcpy(out,p->latest.data(),p->latest.size()*sizeof(float));*seq=p->seq;return n;
}
API void mlc_error(void* h,char* out,int cap) {
    if(!h||!out||cap<=0)return;auto* p=static_cast<Bridge*>(h);std::lock_guard<std::mutex> lock(p->mutex);std::snprintf(out,cap,"%s",p->error.c_str());
}
API void mlc_destroy(void* h){delete static_cast<Bridge*>(h);}
