
LANGUAGE_NODE *equip_desc_str;
LANGUAGE_NODE *trip_element_str;
LANGUAGE_NODE *device_selfsupverv;
LANGUAGE_NODE *binchg_element;
LANGUAGE_NODE *ctrl_rpt_str;
LANGUAGE_NODE *telemeter_element;
LANGUAGE_NODE *telectrl_element;
LANGUAGE_NODE *teleregulate_element;
LANGUAGE_NODE *teleplus_element;
LANGUAGE_NODE *test_op_zgp_element;
LANGUAGE_NODE *test_zpg_element;
LANGUAGE_NODE *telestep_element;
LANGUAGE_NODE *setting_grp_no;
LANGUAGE_NODE *disturb_info_analog_str;
LANGUAGE_NODE *disturb_info_bin_str;
LANGUAGE_NODE *disturb_info_list_str;
LANGUAGE_NODE *fault_info_str;
LANGUAGE_NODE *export_element;
LANGUAGE_NODE *matrix_element;
LANGUAGE_NODE *extended_output_str;
LANGUAGE_NODE *debug_interface_str;
LANGUAGE_NODE *debug_func_ver_str;
LANGUAGE_NODE *fault_info_nof_str;
LANGUAGE_NODE *run_setting_group_str;
LANGUAGE_NODE *edit_setting_group_str;
LANGUAGE_NODE *virtual_enable_bi_str;
LANGUAGE_NODE *enable_bi_str;
LANGUAGE_NODE *section_mode_str;
LANGUAGE_NODE *section_desc_str;
LANGUAGE_NODE *measure_element;
LANGUAGE_NODE *setting_element;
LANGUAGE_NODE *parameter_element;
LANGUAGE_NODE *undef_element;
LANGUAGE_NODE *min_value_str;
LANGUAGE_NODE *max_value_str;
LANGUAGE_NODE *step_value_str;
LANGUAGE_NODE *acc_value_str;
LANGUAGE_NODE *fun_code_str;
LANGUAGE_NODE *inf_code_str;
LANGUAGE_NODE *reserve_str;
LANGUAGE_NODE *station_name;
LANGUAGE_NODE *pri_device_name;
LANGUAGE_NODE *pri_device_no;
LANGUAGE_NODE *equip_name;
LANGUAGE_NODE *equip_type;
LANGUAGE_NODE *instance_name;
LANGUAGE_NODE *program_version_str;
LANGUAGE_NODE *prog_time;
LANGUAGE_NODE *prog_chksum;
LANGUAGE_NODE *subq_no_str;
LANGUAGE_NODE *develop_no_str;
LANGUAGE_NODE *print_page_str;

LANGUAGE_NODE *block_comm_str;
LANGUAGE_NODE *serial_no_str;
LANGUAGE_NODE *description_str;
LANGUAGE_NODE *gs_group_no_str;
LANGUAGE_NODE *gs_data_info_str;
LANGUAGE_NODE *signal_rst_str;

LANGUAGE_NODE *write_err_inf0;
LANGUAGE_NODE *write_err_inf1;
LANGUAGE_NODE *write_err_inf2;
LANGUAGE_NODE *write_err_inf3;
LANGUAGE_NODE *write_err_inf4;
LANGUAGE_NODE *write_err_inf5;
LANGUAGE_NODE *write_err_inf6;

LANGUAGE_NODE *bin_close_str;  
LANGUAGE_NODE *bin_open_str;
LANGUAGE_NODE *trip_act_str;
LANGUAGE_NODE *trip_rec_str;
LANGUAGE_NODE *bi_close_str;
LANGUAGE_NODE *bi_open_str;
LANGUAGE_NODE *supv_alm_str;
LANGUAGE_NODE *supv_inalm_str;
LANGUAGE_NODE *vbi_close_str;
LANGUAGE_NODE *vbi_open_str;
LANGUAGE_NODE *ctrl_close_str;
LANGUAGE_NODE *ctrl_trip_str;
LANGUAGE_NODE *net_stat_str;
LANGUAGE_NODE *net_close_str;
LANGUAGE_NODE *net_open_str;
LANGUAGE_NODE *device_type_str;
LANGUAGE_NODE *event_with_data_str;
LANGUAGE_NODE *event_with_data_trp_str;
LANGUAGE_NODE *event_with_data_alm_str;
LANGUAGE_NODE *event_with_data_chg_str;
LANGUAGE_NODE *ewd_data_str;
LANGUAGE_NODE *ewd_close_str;
LANGUAGE_NODE *ewd_open_str;
//
//const Uint8 *identity_no_line_tab0[] = {"┏━━┯━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓",
//                                        "*=====*=========================================================================================================* ",
//                                        "*=====*=========================================================================================================* "};
//Uint8 identity_no_line_tab1[MAX_LANGUAGE_TYPE_NUM][PRINT_LINE_CHAR_LEN] =       
//                                       {"┃    │                                                          :                                             ┃",
//                                        "|     |                                                           :                                             | ",
//                                        "|     |                                                           :                                             | "};
//const Uint8 *identity_no_line_tab2[] = {"┠──┼────────────────────────────────────────────────────┨",
//                                        "|-----|---------------------------------------------------------------------------------------------------------| ",
//                                        "|-----|---------------------------------------------------------------------------------------------------------| "};
//const Uint8 *identity_no_line_tab3[] = {"┗━━┷━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛",
//                                        "*=====*=========================================================================================================* ",
//                                        "*=====*=========================================================================================================* "};



// 通信点表文件名
const  char *fp_cfg_name = "COMM_INFO_CFG.XML"; // 工具下载的点表文件，103程序根据该文件形成兼容性点表
const  char *fp_act_name = "COMM_INFO_ACT.XML"; // 103程序形成的点表文件模板，提供给工具形成兼容性的COMM_INFO_CFG.XML文件，老配置升级用

// 通信点表文件关键字符串
const char *device_id_str              = "deviceID";
const char *subq_id_str                = "subqNo";

const char *grp_num_str                = "grp_num=\"";
const char *item_num_str               = "item_num=\"";
const char *di_start_str               = "<DI";
const char *di_end_str                 = "/>";
const char *double_quotation_str       = "\"";
const char *gin_grp_str                = "gin_grp=\"";
const char *gin_idx_str                = "gin_idx=\"";
const char *idx_str                    = "index=\"";
const char *trip_grp_strart_str        = "<TripGrp";
const char *trip_grp_end_str           = "</TripGrp";

enum grp_attr{
    FIXED,
    PARENT,
    CHILD,
};


typedef struct
{
    Uint8 type;
    Uint8 attr; // 0表示没有子组，1表示父组(有子组)，2表示子组
    int refer_table_num;
    const char start_str[40];
    const char end_str[40];
    int ((*function)(IEC103 *dp, int index));                  // 功能函数
} COMM_XML_STR;

COMM_XML_STR *comm_xml_str_array;

COMM_XML_STR comm_xml_str_setgrp   = {GSDT_SETTING,           CHILD,   0,   "<SetGrp",                    "</SetGrp",                   NULL,                        };
COMM_XML_STR comm_xml_str_measgrp  = {GSDT_MEASURE,           CHILD,   0,   "<MeasGrp",                   "</MeasGrp",                  NULL,                        };

COMM_XML_STR comm_xml_str_fixed[] =
{
    {GSDT_TRIP,              FIXED,   0,   "<TripGrp",                   "</TripGrp",                  getTripReferTableNum,         },
    {GSDT_TRIP_ZJ,           FIXED,   0,   "<ZJPEGrp",                   "</ZJPEGrp",                  getTripReferTableNum,         },
    {GSDT_SELFSUPERV,        FIXED,   0,   "<SelfGrp",                   "</SelfGrp",                  getSelfsupervReferTableNum,   },
    {GSDT_ENABLE_BI,         FIXED,   0,   "<EBIGrp",                    "</EBIGrp",                   getEnableBiNum,               },
    {GSDT_BINARY,            FIXED,   0,   "<OBIGrp",                    "</OBIGrp",                   getOtherBiNum,                },
    {GSDT_PICKUP_CHG_ZJ,     FIXED,   0,   "<ZJQDGrp",                   "</ZJQDGrp",                  getBinchgReferTableNum,       },
    {GSDT_TELEMETER,         FIXED,   0,   "<TeleMeter",                 "</TeleMeter",                getTelemeterReferTableNum,    },
    {GSDT_TELECTRL,          FIXED,   0,   "<TeleCtrl",                  "</TeleCtrl",                 getTelectrlReferTableNum,     },
    {GSDT_TELEREGULATE,      FIXED,   0,   "<TeleRegulate",              "</TeleRegulate",             getTeleregulateReferTableNum, },
    {GSDT_TELEPLUSE,         FIXED,   0,   "<TelePulse",                 "</TelePulse",                getTelepulseReferTableNum,    },
    {GSDT_TEST_OP,           FIXED,   0,   "<GndTestOp",                 "</GndTestOp",                getTestOpReferTableNum,       },
    {GSDT_TEST_ZPG,          FIXED,   0,   "<GndSelLine",                "</GndSelLine",               getTestZpgReferTableNum,      },
    {GSDT_SETTING,           PARENT,  0,   "<Settings",                  "</Settings",                 addSetGrp,                    },
    {GSDT_MEASURE,           PARENT,  0,   "<Measure",                   "</Measure",                  addMeasGrp,                   },
    {GSDT_FAULTINFO,         FIXED,   0,   "<FaultValue",                "</FaultValue",               getFaultInfoReferTableNum,    },
};

// IEC103待翻译字符串，该字符串识别符
const IEC103_TRANSLATE_STR iec103_translate_str_array[]=
{
    {&equip_desc_str,               "IEC103_EQUIP_DESC",       },
    {&trip_element_str,             "IEC103_TRIP_ELEMENT",     },
    {&device_selfsupverv,           "IEC103_SELFSUPERVISION",  },
    {&binchg_element,               "IEC103_BINARY",           },
    {&ctrl_rpt_str,                 "IEC103_CTRL_RRT",         },
    {&telemeter_element,            "IEC103_TELEMETER",        },
    {&telectrl_element,             "IEC103_TELECTRL",         },
    {&teleregulate_element,         "IEC103_TELEREGULATE",     },
    {&teleplus_element,             "IEC103_TELEPLUS",         },
    {&test_op_zgp_element,          "IEC103_TEST_OP_ZGP",      },
    {&test_zpg_element,             "IEC103_TEST_ZGP",         },
    {&telestep_element,             "IEC103_TELESTEP",         },
    {&setting_grp_no,               "IEC103_SETTING_GROUP",    },
    {&disturb_info_analog_str,      "IEC103_DISTURB_ANALOG",   },
    {&disturb_info_bin_str,         "IEC103_DISTURB_BINARY",   },
    {&disturb_info_list_str,        "IEC103_DISTURB_INFO",     },
    {&fault_info_str,               "IEC103_FAULTINFO",        },
    {&export_element,               "IEC103_EXPORT",           },
    {&matrix_element,               "MATRIX_DESCRIPTION",      },
    {&extended_output_str,          "IEC103_EXTENDED_OUTPUT",  },
    {&debug_interface_str,          "IEC103_DEBUG_INTERFACE",  },    
    {&debug_func_ver_str,           "IEC103_DEBUG_FUNC_VER",   },
    {&fault_info_nof_str,           "IEC103_FAULT_NOF",        },
    {&run_setting_group_str,        "RUN_SETTING_GROUP",       },
    {&edit_setting_group_str,       "EDIT_SETTING_GROUP",      },
    {&virtual_enable_bi_str,        "VIRTUAL_ENABLE_BI",       },
    {&enable_bi_str,                "IEC103_ENABLE_BI",        },
    {&section_mode_str,             "SECTION_MODE_STR",        },
    {&section_desc_str,             "SECTION_DESC_STR",        },
    {&measure_element,              "IEC103_MEASURE",          },
    {&setting_element,              "IEC103_SETTING",          },
    {&parameter_element,            "IEC103_PARAMETER",        },
    {&undef_element,                "IEC103_UNDEF",            },
    {&min_value_str,                "IEC103_MIN_VALUE",        },
    {&max_value_str,                "IEC103_MAX_VALUE",        },
    {&step_value_str,               "IEC103_STEP_VALUE",       },
    {&acc_value_str,                "IEC103_ACC_VALUE",        },
    {&fun_code_str,                 "IEC103_FUN_CODE",         },
    {&inf_code_str,                 "IEC103_INF_CODE",         },
    {&reserve_str,                  "IEC103_RESERVE",          },
        
    {&station_name,                 "STATION_NAME",            },
    {&pri_device_name,              "PRI_DEVICE_NAME",         },
    {&pri_device_no,                "PRI_DEVICE_NO",           },
    {&equip_name,                   "EQUIP_NAME",              },
    {&equip_type,                   "EQUIP_TYPE",              },
    {&instance_name,                "INSTANCE_NAME",           },
    {&program_version_str,          "PROG_VERSION",            },
    {&prog_time,                    "PROG_TIME",               },
    {&prog_chksum,                  "PROG_CHKSUM",             },
    {&subq_no_str,                  "PROG_MANAGE",             },
    {&develop_no_str,               "PROG_DEVELOP",            },
    
    {&print_page_str,               "PRINT_PAGE",              },

    {&block_comm_str,               "BLOCK_COMM",              },
    {&serial_no_str,                "SERIAL_NO",               },
    {&description_str,              "DESCRIPTION",             },
    {&gs_group_no_str,              "GS_GROUP_NO",             },
    {&gs_data_info_str,             "GS_DATA_INFO",            },
    {&signal_rst_str,               "SIGNAL_RST",              },
    
    {&write_err_inf0,               "WRITE_ERR_INF0",          },
    {&write_err_inf1,               "WRITE_ERR_INF1",          },
    {&write_err_inf2,               "WRITE_ERR_INF2",          },
    {&write_err_inf3,               "WRITE_ERR_INF3",          },
    {&write_err_inf4,               "WRITE_ERR_INF4",          },
    {&write_err_inf5,               "WRITE_ERR_INF5",          },
    {&write_err_inf6,               "WRITE_ERR_INF6",          },

    {&bin_close_str,                "IEC103_BIN_CLOSE",        },
    {&bin_open_str,                 "IEC103_BIN_OPEN",         },
    {&trip_act_str,                 "IEC103_TRIP_ACT",         },
    {&trip_rec_str,                 "IEC103_TRIP_REV",         },
    {&bi_close_str,                 "IEC103_BI_CLOSE",         },
    {&bi_open_str,                  "IEC103_BI_OPEN",          },
    {&supv_alm_str,                 "IEC103_SUPV_ALM",         },
    {&supv_inalm_str,               "IEC103_SUPV_INALM",       },
    {&vbi_close_str,                "IEC103_VBI_CLOSE",        },
    {&vbi_open_str,                 "IEC103_VBI_OPEN",         },
    {&ctrl_close_str,               "IEC103_CTRL_CLOSE",       },
    {&ctrl_trip_str,                "IEC103_CTRL_TRIP",        },
    {&net_stat_str,                 "IEC103_NET_STAT",         },
    {&net_close_str,                "IEC103_NET_CLOSE",        },
    {&net_open_str,                 "IEC103_NET_OPEN",         },
    {&device_type_str,              "IEC103_DEVICE_TYPE",      },
    {&event_with_data_str,          "IEC103_EWD_TYPE",         },
    {&event_with_data_trp_str,      "IEC103_EWD_TRP_TYPE",     },
    {&event_with_data_alm_str,      "IEC103_EWD_ALM_TYPE",     },
    {&event_with_data_chg_str,      "IEC103_EWD_CHG_TYPE",     },
    {&ewd_data_str,                 "IEC103_EWD_DATA_TYPE",    },
    {&ewd_close_str,                "IEC103_EWD_CLOSE",        },
    {&ewd_open_str,                 "IEC103_EWD_OPEN",         },
};

