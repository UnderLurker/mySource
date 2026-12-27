//
// Created by 常笑男 on 2026/3/14.
//
#include "m4a/m4a_hint_track_formats.h"

namespace myUtil {

bool SrtpHintSampleEntry::ProcessFullBox(std::fstream& file) {
    uint32_t pos = 0;
    size_t len = 8;
    uint8_t* buf = new uint8_t[len];
    file.read((char*)buf, len);
    ReadData(buf, hintTrackVersion, pos);
    ReadData(buf, highestCompatibleVersion, pos);
    ReadData(buf, maxPacketSize, pos);
    delete[] buf;
    return SUCCESS == ProcessChildBox(file, _header.BodySize() - len);
}

bool TimeScaleEntry::ProcessFullBox(std::fstream& file) {
    uint32_t len = sizeof(timeScale);
    uint8_t buf[len];
    uint32_t pos = 0;
    file.read((char*)buf, len);
    ReadData(buf, timeScale, pos);
    return true;
}

bool TimeOffset::ProcessFullBox(std::fstream& file) {
    uint32_t len = sizeof(offset);
    uint8_t buf[len];
    uint32_t pos = 0;
    file.read((char*)buf, len);
    ReadData(buf, offset, pos);
    return true;
}

std::shared_ptr<Box> SRTPProcessBox::SchemeTypeBox() {
    auto& schm = _boxes[BoxType::SCHM];
    return schm.empty() ? nullptr : schm.front();
}

std::shared_ptr<Box> SRTPProcessBox::SchemeInformationBox() {
    auto& schm = _boxes[BoxType::SCHI];
    return schm.empty() ? nullptr : schm.front();
}

M4AStatus SRTPProcessBox::ProcessData(std::fstream& file) {
    FullBox::ProcessFullBox(file);
    size_t len   = sizeof(uint32_t) * 4;
    uint8_t* buf = new uint8_t[len];
    file.read((char*)buf, len);
    uint32_t pos = 0;
    ReadData(buf, encryptionAlgorithmRtp, pos);
    ReadData(buf, encryptionAlgorithmRtcp, pos);
    ReadData(buf, integrityAlgorithmRtp, pos);
    ReadData(buf, integrityAlgorithmRtcp, pos);
    delete[] buf;
    ProcessChildBox(file, _header.BodySize() - 4 - len);
    return SUCCESS;
}
} // namespace myUtil
