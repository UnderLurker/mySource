//
// Created by 常笑男 on 2026/12/12.
//

#ifndef _M4A_HINT_TRACK_FORMATS_H
#define _M4A_HINT_TRACK_FORMATS_H

#include "m4a/m4a_common.h"

namespace myUtil {
// SRTP
struct SrtpHintSampleEntry : public SampleEntry, public Box {
    uint16_t hintTrackVersion         = 1;
    uint16_t highestCompatibleVersion = 1;
    uint32_t maxPacketSize;
    SubBoxMap additionalData() { return _boxes; }
    bool ProcessFullBox(std::fstream& file) override;
};

// 'RTP '
using RtpHintSampleEntry = SrtpHintSampleEntry;

// TIMS
struct TimeScaleEntry : public Box {
    uint32_t timeScale;
    bool ProcessFullBox(std::fstream& file) override;
};

// TSRO
struct TimeOffset : public Box {
    int32_t offset;
    bool ProcessFullBox(std::fstream& file) override;
};

// SNRO
using SequenceOffset = TimeOffset;

// SRPP
struct SRTPProcessBox : public FullBox {
    uint32_t encryptionAlgorithmRtp;
    uint32_t encryptionAlgorithmRtcp;
    uint32_t integrityAlgorithmRtp;
    uint32_t integrityAlgorithmRtcp;
    std::shared_ptr<Box> SchemeTypeBox();
    std::shared_ptr<Box> SchemeInformationBox();
    M4AStatus ProcessData(std::fstream& file) override;
};
} // namespace myUtil

#endif // _M4A_HINT_TRACK_FORMATS_H
