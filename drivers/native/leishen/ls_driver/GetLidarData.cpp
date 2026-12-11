#include "GetLidarData.h"

GetLidarData::GetLidarData()
    : iDataPort(0), isSetOriAngle(false), isQuit(false), timestamp_nsce(0), allTimestamp(0), PointIntervalT_ns(0), m_UTC_Time{}
{
}
GetLidarData::~GetLidarData()
{
    LidarStop();
}

void GetLidarData::setCallbackFunction(Fun* callbackValue)
{
	callback = callbackValue;
}

void GetLidarData::LidarStar()
{
	if (worker_.joinable()) return;
	isQuit = false;
	worker_ = std::thread(&GetLidarData::LidarRun, this);
}

void GetLidarData::LidarStop()
{
	isQuit = true;
	if (worker_.joinable()) worker_.join();
}

bool GetLidarData::setEcho_SingleOrDouble(int value)
{
	Model = value;
	return true;
}

void GetLidarData::sendLidarData()
{
	//printf("Model = %d, all_lidardata = %d, all_lidardata_d = %d\n", Model, all_lidardata.size(), all_lidardata_d.size());
	if (callback == NULL) {
		all_lidardata.clear();
		all_lidardata_d.clear();
		return;
	}
	if (Model == 0)
	{
		all_lidardata.insert(all_lidardata.end(), all_lidardata_d.begin(), all_lidardata_d.end());
		(*callback)(all_lidardata, iDataPort);

	}
	else if (Model == 1)
	{
		(*callback)(all_lidardata, iDataPort);
		//printf("all_lidardata size = %d\n", all_lidardata.size());
	}

	else if (Model == 2)
	{
		(*callback)(all_lidardata_d, iDataPort);
	}
	all_lidardata.clear();
	all_lidardata_d.clear();
}

void GetLidarData::CollectionDataArrive(void * pData, uint16_t len)
{
	// The decoders read at most 1212 bytes. Reject oversized UDP datagrams to
	// prevent the old fixed-size queue buffer from being overwritten.
	if (pData != NULL && len >= 1206 && len <= 1212)
	{
		unsigned char *dataV = new unsigned char[1212];
		memset(dataV, 0, 1212);
		memcpy(dataV, pData, len);
		std::lock_guard<std::mutex> lock(m_mutex);
		if (allDataValue.size() >= 4096) { delete[] dataV; return; }
		allDataValue.push(dataV);
	}
}

bool GetLidarData::hasQueuedData()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return !allDataValue.empty();
}

void GetLidarData::clearQueue(std::queue<unsigned char *>& m_queue)
{
	while (!m_queue.empty()) {
		delete[] m_queue.front();
		m_queue.pop();
	}
}