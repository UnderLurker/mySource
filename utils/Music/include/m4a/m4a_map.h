//
// Created by 常笑男 on 2025/4/4.
//

#ifndef _M4A_MAP_H
#define _M4A_MAP_H

#include <map>

#include "m4a/m4a_file_delivery_format_support.h"
#include "m4a/m4a_general.h"
#include "m4a/m4a_hint_track_formats.h"
#include "m4a/m4a_metadata_support.h"
#include "m4a/m4a_movie.h"
#include "m4a/m4a_movie_fragments.h"
#include "m4a/m4a_post_decoder_requirements_on_media.h"
#include "m4a/m4a_sample_group.h"
#include "m4a/m4a_sample_tables.h"
#include "m4a/m4a_segments.h"
#include "m4a/m4a_sub_tracks.h"
#include "m4a/m4a_support_for_incomplete_tracks.h"
#include "m4a/m4a_support_for_protected_streams.h"
#include "m4a/m4a_track.h"
#include "m4a/m4a_track_data_layout.h"
#include "m4a/m4a_track_media.h"
#include "m4a/m4a_track_time.h"
#include "m4a/m4a_user_data.h"

namespace myUtil {

using BoxCreator = std::function<std::shared_ptr<Box>()>;

const std::map<BoxType, BoxCreator> BoxMap = {
    // common
    {myUtil::BoxType::FTYP, []() { return std::make_shared<FileTypeBox>(); }                            },
    // general
    {myUtil::BoxType::MDAT, []() { return std::make_shared<MediaDataBox>(); }                           },
    {myUtil::BoxType::FREE, []() { return std::make_shared<FreeBox>(); }                                },
    {myUtil::BoxType::SKIP, []() { return std::make_shared<SkipBox>(); }                                },
    {myUtil::BoxType::PDIN, []() { return std::make_shared<ProgressiveDownloadInfoBox>(); }             },
    // movie
    {myUtil::BoxType::MOOV, []() { return std::make_shared<MovieBox>(); }                               },
    {myUtil::BoxType::MVHD, []() { return std::make_shared<MovieHeaderBox>(); }                         },
    // track
    {myUtil::BoxType::TRAK, []() { return std::make_shared<TrackBox>(); }                               },
    {myUtil::BoxType::TKHD, []() { return std::make_shared<TrackHeaderBox>(); }                         },
    {myUtil::BoxType::TREF, []() { return std::make_shared<TrackReferenceTypeBox>(); }                  },
    {myUtil::BoxType::TRGR, []() { return std::make_shared<TrackGroupTypeBox>(); }                      },
    // track media
    {myUtil::BoxType::MDIA, []() { return std::make_shared<MediaBox>(); }                               },
    {myUtil::BoxType::MDHD, []() { return std::make_shared<MediaHeaderBox>(); }                         },
    {myUtil::BoxType::HDLR, []() { return std::make_shared<HandlerBox>(); }                             },
    {myUtil::BoxType::MINF, []() { return std::make_shared<MediaInformationBox>(); }                    },
    {myUtil::BoxType::NMHD, []() { return std::make_shared<NullMediaHeaderBox>(); }                     },
    {myUtil::BoxType::ELNG, []() { return std::make_shared<ExtendedLanguageBox>(); }                    },
    // sample tables
    {myUtil::BoxType::STBL, []() { return std::make_shared<SampleTableBox>(); }                         },
    {myUtil::BoxType::STSD, []() { return std::make_shared<SampleDescriptionBox>(); }                   },
    {myUtil::BoxType::STDP, []() { return std::make_shared<DegradationPriorityBox>(); }                 },
    // track time
    {myUtil::BoxType::STTS, []() { return std::make_shared<TimeToSampleBox>(); }                        },
    {myUtil::BoxType::CTTS, []() { return std::make_shared<CompositionOffsetBox>(); }                   },
    {myUtil::BoxType::CSLG, []() { return std::make_shared<CompositionToDecodeBox>(); }                 },
    {myUtil::BoxType::STSS, []() { return std::make_shared<SyncSampleBox>(); }                          },
    {myUtil::BoxType::STSH, []() { return std::make_shared<ShadowSyncSampleBox>(); }                    },
    {myUtil::BoxType::SDTP, []() { return std::make_shared<SampleDependencyTypeBox>(); }                },
    {myUtil::BoxType::EDTS, []() { return std::make_shared<EditBox>(); }                                },
    {myUtil::BoxType::ELST, []() { return std::make_shared<EditListBox>(); }                            },
    // track data layout
    {myUtil::BoxType::DINF, []() { return std::make_shared<DataInformationBox>(); }                     },
    {myUtil::BoxType::URL,  []() { return std::make_shared<DataEntryUrlBox>(); }                        },
    {myUtil::BoxType::URN,  []() { return std::make_shared<DataEntryUrnBox>(); }                        },
    {myUtil::BoxType::DREF, []() { return std::make_shared<DataReferenceBox>(); }                       },
    {myUtil::BoxType::STSZ, []() { return std::make_shared<SampleSizeBox>(); }                          },
    {myUtil::BoxType::STZ2, []() { return std::make_shared<CompactSampleSizeBox>(); }                   },
    {myUtil::BoxType::STSC, []() { return std::make_shared<SampleToChunkBox>(); }                       },
    {myUtil::BoxType::STCO, []() { return std::make_shared<ChunkOffsetBox>(); }                         },
    {myUtil::BoxType::CO64, []() { return std::make_shared<ChunkLargeOffsetBox>(); }                    },
    {myUtil::BoxType::PADB, []() { return std::make_shared<PaddingBitsBox>(); }                         },
    {myUtil::BoxType::SUBS, []() { return std::make_shared<SubSampleInformationBox>(); }                },
    {myUtil::BoxType::SAIZ, []() { return std::make_shared<SampleAuxiliaryInformationSizesBox>(); }     },
    {myUtil::BoxType::SAIO, []() { return std::make_shared<SampleAuxiliaryInformationOffsetsBox>(); }   },
    // movie fragments
    {myUtil::BoxType::MVEX, []() { return std::make_shared<MovieExtendsBox>(); }                        },
    {myUtil::BoxType::MEHD, []() { return std::make_shared<MovieExtendsHeaderBox>(); }                  },
    {myUtil::BoxType::TREX, []() { return std::make_shared<TrackExtendsBox>(); }                        },
    {myUtil::BoxType::MOOF, []() { return std::make_shared<MovieFragmentBox>(); }                       },
    {myUtil::BoxType::MFHD, []() { return std::make_shared<MovieFragmentHeaderBox>(); }                 },
    {myUtil::BoxType::TRAF, []() { return std::make_shared<TrackFragmentBox>(); }                       },
    {myUtil::BoxType::TFHD, []() { return std::make_shared<TrackFragmentHeaderBox>(); }                 },
    {myUtil::BoxType::TRUN, []() { return std::make_shared<TrackRunBox>(); }                            },
    {myUtil::BoxType::MFRA, []() { return std::make_shared<MovieFragmentRandomAccessBox>(); }           },
    {myUtil::BoxType::TFRA, []() { return std::make_shared<TrackFragmentRandomAccessBox>(); }           },
    {myUtil::BoxType::MFRO, []() { return std::make_shared<MovieFragmentRandomAccessOffsetBox>(); }     },
    {myUtil::BoxType::TFDT, []() { return std::make_shared<TrackFragmentBaseMediaDecodeTimeBox>(); }    },
    {myUtil::BoxType::LEVA, []() { return std::make_shared<LevelAssignmentBox>(); }                     },
    {myUtil::BoxType::TREP, []() { return std::make_shared<TrackExtensionPropertiesBox>(); }            },
    {myUtil::BoxType::ASSP, []() { return std::make_shared<AlternativeStartupSequencePropertiesBox>(); }},
    // sample group
    {myUtil::BoxType::SBGP, []() { return std::make_shared<SampleToGroupBox>(); }                       },
    {myUtil::BoxType::SGPD, []() { return std::make_shared<SampleGroupDescriptionBox>(); }              },
    // user data
    {myUtil::BoxType::UDTA, []() { return std::make_shared<UserDataBox>(); }                            },
    {myUtil::BoxType::CPRT, []() { return std::make_shared<CopyrightBox>(); }                           },
    {myUtil::BoxType::TSEL, []() { return std::make_shared<TrackSelectionBox>(); }                      },
    {myUtil::BoxType::KIND, []() { return std::make_shared<KindBox>(); }                                },
    // metadata support
    {myUtil::BoxType::META, []() { return std::make_shared<MetaBox>(); }                                },
    {myUtil::BoxType::XML,  []() { return std::make_shared<XMLBox>(); }                                 },
    {myUtil::BoxType::BXML, []() { return std::make_shared<BinaryXMLBox>(); }                           },
    {myUtil::BoxType::ILOC, []() { return std::make_shared<ItemLocationBox>(); }                        },
    {myUtil::BoxType::PITM, []() { return std::make_shared<PrimaryItemBox>(); }                         },
    {myUtil::BoxType::IPRO, []() { return std::make_shared<ItemProtectionBox>(); }                      },
    {myUtil::BoxType::IINF, []() { return std::make_shared<ItemInfoBox>(); }                            },
    {myUtil::BoxType::INFE, []() { return std::make_shared<ItemInfoEntry>(); }                          },
    {myUtil::BoxType::MECO, []() { return std::make_shared<AdditionalMetadataContainerBox>(); }         },
    {myUtil::BoxType::MERE, []() { return std::make_shared<MetaboxRelationBox>(); }                     },
    {myUtil::BoxType::IDAT, []() { return std::make_shared<ItemDataBox>(); }                            },
    {myUtil::BoxType::IREF, []() { return std::make_shared<ItemReferenceBox>(); }                       },
    // support for protected streams
    {myUtil::BoxType::SINF, []() { return std::make_shared<ProtectionSchemeInformationBox>(); }         },
    {myUtil::BoxType::FRMA, []() { return std::make_shared<OriginalFormatBox>(); }                      },
    {myUtil::BoxType::SCHM, []() { return std::make_shared<SchemeTypeBox>(); }                          },
    {myUtil::BoxType::SCHI, []() { return std::make_shared<SchemeInformationBox>(); }                   },
    // file delivery format support
    {myUtil::BoxType::PAEN, []() { return std::make_shared<PartitionEntry>(); }                         },
    {myUtil::BoxType::FPAR, []() { return std::make_shared<FilePartitionBox>(); }                       },
    {myUtil::BoxType::FECR, []() { return std::make_shared<FECReservoirBox>(); }                        },
    {myUtil::BoxType::SEGR, []() { return std::make_shared<FDSessionGroupBox>(); }                      },
    {myUtil::BoxType::FIRE, []() { return std::make_shared<FileReservoirBox>(); }                       },
    // sub tracks
    {myUtil::BoxType::STRK, []() { return std::make_shared<SubTrack>(); }                               },
    {myUtil::BoxType::STRI, []() { return std::make_shared<SubTrackInformation>(); }                    },
    {myUtil::BoxType::STRD, []() { return std::make_shared<SubTrackDefinition>(); }                     },
    {myUtil::BoxType::STSG, []() { return std::make_shared<SubTrackSampleGroupBox>(); }                 },
    // post-decoder requirements on media
    {myUtil::BoxType::RINF, []() { return std::make_shared<RestrictedSchemeInfoBox>(); }                },
    {myUtil::BoxType::STVI, []() { return std::make_shared<StereoVideoBox>(); }                         },
    {myUtil::BoxType::STYP, []() { return std::make_shared<SegmentTypeBox>(); }                         },
    {myUtil::BoxType::SIDX, []() { return std::make_shared<SegmentIndexBox>(); }                        },
    {myUtil::BoxType::SSIX, []() { return std::make_shared<SubsegmentIndexBox>(); }                     },
    {myUtil::BoxType::PRFT, []() { return std::make_shared<ProducerReferenceTimeBox>(); }               },
    // support for incomplete tracks
    {myUtil::BoxType::CINF, []() { return std::make_shared<CompleteTrackInfoBox>(); }                   },
    // hint track formats
    {myUtil::BoxType::RTP, []() { return std::make_shared<RtpHintSampleEntry>(); }                      },
    {myUtil::BoxType::TIMS, []() { return std::make_shared<TimeScaleEntry>(); }                         },
    {myUtil::BoxType::TSRO, []() { return std::make_shared<TimeOffset>(); }                             },
    {myUtil::BoxType::SNRO, []() { return std::make_shared<SequenceOffset>(); }                         },
    {myUtil::BoxType::SRTP, []() { return std::make_shared<SrtpHintSampleEntry>(); }                    },
    {myUtil::BoxType::SRPP, []() { return std::make_shared<SRTPProcessBox>(); }                         },

};
} // namespace myUtil

#endif // _M4A_MAP_H
