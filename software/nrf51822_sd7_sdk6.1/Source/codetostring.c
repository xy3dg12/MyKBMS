
#include "codetostring.h"

const char * const apcHciErrCodeString[] =
{
    "HCI_SUCCESS",                                    // 0x00
    "HCI_ILLEGAL_COMMAND",                        // 0x01
    "HCI_NO_CONNECTION",                          // 0x02
    "HCI_HW_FAILURE",                             // 0x03
    "HCI_PAGE_TIMEOUT",                           // 0x04
    "HCI_AUTH_FAILURE",                           // 0x05
    "HCI_KEY_MISSING",                            // 0x06
    "HCI_MEMORY_FULL",                            // 0x07
    "HCI_CONNECTION_TOUT",                        // 0x08
    "HCI_MAX_NUM_OF_CONNECTIONS",                 // 0x09
    "HCI_MAX_NUM_OF_SCOS",                        // 0x0A
    "HCI_CONNECTION_EXISTS",                      // 0x0B
    "HCI_COMMAND_DISALLOWED",                     // 0x0C
    "HCI_HOST_REJECT_RESOURCES",                  // 0x0D
    "HCI_HOST_REJECT_SECURITY",                   // 0x0E
    "HCI_HOST_REJECT_DEVICE",                     // 0x0F
    "HCI_HOST_TIMEOUT",                           // 0x10
    "HCI_UNSUPPORTED_VALUE",                      // 0x11
    "HCI_ILLEGAL_PARAMETER_FMT",                  // 0x12
    "HCI_PEER_USER",                              // 0x13
    "HCI_PEER_LOW_RESOURCES",                     // 0x14
    "HCI_PEER_POWER_OFF",                         // 0x15
    "HCI_CONN_CAUSE_LOCAL_HOST",                  // 0x16
    "HCI_REPEATED_ATTEMPTS",                      // 0x17
    "HCI_PAIRING_NOT_ALLOWED",                    // 0x18
    "HCI_UNKNOWN_LMP_PDU",                        // 0x19
    "HCI_UNSUPPORTED_REM_FEATURE",                // 0x1A
    "HCI_SCO_OFFSET_REJECTED",                    // 0x1B
    "HCI_SCO_INTERVAL_REJECTED",                  // 0x1C
    "HCI_SCO_AIR_MODE",                           // 0x1D
    "HCI_INVALID_LMP_PARAM",                      // 0x1E
    "HCI_UNSPECIFIED",                            // 0x1F
    "HCI_UNSUPPORTED_LMP_FEATURE",                // 0x20
    "HCI_ROLE_CHANGE_NOT_ALLOWED",                // 0x21
    "HCI_LMP_RESPONSE_TIMEOUT",                   // 0x22
    "HCI_LMP_ERR_TRANS_COLLISION",                // 0x23
    "HCI_LMP_PDU_NOT_ALLOWED",                    // 0x24
    "HCI_ENCRY_MODE_NOT_ACCEPTABLE",              // 0x25
    "HCI_UNIT_KEY_USED",                          // 0x26
    "HCI_QOS_NOT_SUPPORTED",                      // 0x27
    "HCI_INSTANT_PASSED",                         // 0x28
    "HCI_PAIRING_WITH_UNIT_KEY_NOT_SUPPORTED",    // 0x29
    "HCI_DIFF_TRANSACTION_COLLISION",             // 0x2A
    "HCI_UNDEFINED_0x2B",                         // 0x2B
    "HCI_QOS_UNACCEPTABLE_PARAM",                 // 0x2C
    "HCI_QOS_REJECTED",                           // 0x2D
    "HCI_CHAN_CLASSIF_NOT_SUPPORTED",             // 0x2E
    "HCI_INSUFFCIENT_SECURITY",                   // 0x2F
    "HCI_PARAM_OUT_OF_RANGE",                     // 0x30
    "HCI_UNDEFINED_0x31",                         // 0x31
    "HCI_ROLE_SWITCH_PENDING",                    // 0x32
    "HCI_UNDEFINED_0x33",                         // 0x33
    "HCI_RESERVED_SLOT_VIOLATION",                // 0x34
    "HCI_ROLE_SWITCH_FAILED",                     // 0x35
    "HCI_INQ_RSP_DATA_TOO_LARGE",                 // 0x36
    "HCI_SIMPLE_PAIRING_NOT_SUPPORTED",           // 0x37
    "HCI_HOST_BUSY_PAIRING",                      // 0x38
    "HCI_REJ_NO_SUITABLE_CHANNEL",                // 0x39
    "HCI_CONTROLLER_BUSY",                        // 0x3A
    "HCI_UNACCEPT_CONN_INTERVAL",                 // 0x3B
    "HCI_DIRECTED_ADVERTISING_TIMEOUT",           // 0x3C
    "HCI_CONN_TOUT_DUE_TO_MIC_FAILURE",           // 0x3D
    "HCI_CONN_FAILED_ESTABLISHMENT",              // 0x3E
    "HCI_MAC_CONNECTION_FAILED",                  // 0x3F

/* ConnectionLess Broadcast errors */
    "HCI_LT_ADDR_ALREADY_IN_USE",                 // 0x40
    "HCI_LT_ADDR_NOT_ALLOCATED",                  // 0x41
    "HCI_CLB_NOT_ENABLED",                        // 0x42
    "HCI_CLB_DATA_TOO_BIG",                       // 0x43
};

const char * const apcSysEventString[] =
{
    "NRF_EVT_HFCLKSTARTED",                             /**< Event indicating that the HFCLK has started. */
    "NRF_EVT_POWER_FAILURE_WARNING",                    /**< Event indicating that a power failure warning has occurred. */
    "NRF_EVT_FLASH_OPERATION_SUCCESS",                  /**< Event indicating that the ongoing flash operation has completed successfully. */
    "NRF_EVT_FLASH_OPERATION_ERROR",                    /**< Event indicating that the ongoing flash operation has timed out with an error. */
    "NRF_EVT_RADIO_BLOCKED",                            /**< Event indicating that a radio timeslot was blocked. */
    "NRF_EVT_RADIO_CANCELED",                           /**< Event indicating that a radio timeslot was canceled by SoftDevice. */
    "NRF_EVT_RADIO_SIGNAL_CALLBACK_INVALID_RETURN",     /**< Event indicating that a radio signal callback handler return was invalid. */
    "NRF_EVT_RADIO_SESSION_IDLE",                       /**< Event indicating that a radio session is idle. */
    "NRF_EVT_RADIO_SESSION_CLOSED",                     /**< Event indicating that a radio session is closed. */
};


const char * const apcBleEventString[] =
{
// #define BLE_EVT_INVALID        0x00
// #define BLE_EVT_BASE           0x01
    "",                                                 // 0
    "BLE_EVT_TX_COMPLETE",                              // 1 /**< Transmission Complete. */
    "BLE_EVT_USER_MEM_REQUEST",                         // 2 /**< User Memory request. */
    "BLE_EVT_USER_MEM_RELEASE",                         // 3 /**< User Memory release. */
    "",                                                 // 4
    "",                                                 // 5
    "",                                                 // 6
    "",                                                 // 7
    "",                                                 // 8
    "",                                                 // 9
    "",                                                 // a
    "",                                                 // b
    "",                                                 // c
    "",                                                 // d
    "",                                                 // e
    "",                                                 // f

    // #define BLE_GAP_EVT_BASE       0x10
    "BLE_GAP_EVT_CONNECTED",                            // 0 /*16*< Connection established. */
    "BLE_GAP_EVT_DISCONNECTED",                         // 1 /*17*< Disconnected from peer. */
    "BLE_GAP_EVT_CONN_PARAM_UPDATE",                    // 2 /*18*< Connection Parameters updated. */
    "BLE_GAP_EVT_SEC_PARAMS_REQUEST",                   // 3 /*19*< Request to provide security parameters. */
    "BLE_GAP_EVT_SEC_INFO_REQUEST",                     // 4 /*20*< Request to provide security information. */
    "BLE_GAP_EVT_PASSKEY_DISPLAY",                      // 5 /*21*< Request to display a passkey to the user. */
    "BLE_GAP_EVT_AUTH_KEY_REQUEST",                     // 6 /*22*< Request to provide an authentication key. */
    "BLE_GAP_EVT_AUTH_STATUS",                          // 7 /*23*< Authentication procedure completed with status. */
    "BLE_GAP_EVT_CONN_SEC_UPDATE",                      // 8 /*24*< Connection security updated. */
    "BLE_GAP_EVT_TIMEOUT",                              // 9 /*25*< Timeout expired. */
    "BLE_GAP_EVT_RSSI_CHANGED",                         // a /*26*< Signal strength measurement report. */
    "",                                                 // b
    "",                                                 // c
    "",                                                 // d
    "",                                                 // e
    "",                                                 // f

    // 0x20
    "", "", "", "",   "", "", "", "",
    "", "", "", "",   "", "", "", "",

    // #define BLE_GATTC_EVT_BASE     0x30
    "BLE_GATTC_EVT_PRIM_SRVC_DISC_RSP",                 // 0 /**< Primary Service Discovery Response event.  */
    "BLE_GATTC_EVT_REL_DISC_RSP",                       // 1 /**< Relationship Discovery Response event. */
    "BLE_GATTC_EVT_CHAR_DISC_RSP",                      // 2 /**< Characteristic Discovery Response event. */
    "BLE_GATTC_EVT_DESC_DISC_RSP",                      // 3 /**< Descriptor Discovery Response event. */
    "BLE_GATTC_EVT_CHAR_VAL_BY_UUID_READ_RSP",          // 4 /**< Read By UUID Response event. */
    "BLE_GATTC_EVT_READ_RSP",                           // 5 /**< Read Response event. */
    "BLE_GATTC_EVT_CHAR_VALS_READ_RSP",                 // 6 /**< Read multiple Response event. */
    "BLE_GATTC_EVT_WRITE_RSP",                          // 7 /**< Write Response event. */
    "BLE_GATTC_EVT_HVX",                                // 8 /**< Handle Value Notification or Indication event. */
    "BLE_GATTC_EVT_TIMEOUT",                            // 9 /**< Timeout event. */
    "",                                                 // a
    "",                                                 // b
    "",                                                 // c
    "",                                                 // d
    "",                                                 // e
    "",                                                 // f

    // 0x40
    "", "", "", "",   "", "", "", "",
    "", "", "", "",   "", "", "", "",

    // #define BLE_GATTS_EVT_BASE     0x50
    "BLE_GATTS_EVT_WRITE",                              // 0 /**< Write operation performed. */
    "BLE_GATTS_EVT_RW_AUTHORIZE_REQUEST",               // 1 /**< Read/Write Authorization request. */
    "BLE_GATTS_EVT_SYS_ATTR_MISSING",                   // 2 /**< A persistent system attribute access is pending, awaiting a sd_ble_gatts_sys_attr_set(). */
    "BLE_GATTS_EVT_HVC",                                // 3 /**< Handle Value Confirmation. */
    "BLE_GATTS_EVT_SC_CONFIRM",                         // 4 /**< Service Changed Confirmation. */
    "BLE_GATTS_EVT_TIMEOUT",                            // 5 /**< Timeout. */
    "",                                                 // 6
    "",                                                 // 7
    "",                                                 // 8
    "",                                                 // 9
    "",                                                 // a
    "",                                                 // b
    "",                                                 // c
    "",                                                 // d
    "",                                                 // e
    "",                                                 // f

    // 0x60
    "", "", "", "",   "", "", "", "",
    "", "", "", "",   "", "", "", "",

    // #define BLE_L2CAP_EVT_BASE     0x70
    "BLE_L2CAP_EVT_RX"                                  /**< L2CAP packet received. */
};
