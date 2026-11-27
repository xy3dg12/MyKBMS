
#ifndef DEVICE_MANAGER_H__
#define DEVICE_MANAGER_H__

//////////////////////////////////////////////////////////////////////////
#define DM_GATT_CCCD_COUNT           4

//////////////////////////////////////////////////////////////////////////
typedef struct
{
    ble_gap_irk_t  irk;       /**< IRK of peer. */
    ble_gap_addr_t peer_addr; /**< Address of peer device. */
    uint16_t       div;       /**< Peer's diversifier. */
    uint8_t        id_bitmap; /**< Contains information which of the fields above (irk, addr or both) is valid. */
} peer_id_t;
STATIC_ASSERT(sizeof(peer_id_t) % 4 == 0);

typedef struct
{
    ble_gap_sec_keys_t local_kex;      /**< Bit-map indicating local keys exchanged and keys itself. */
    ble_gap_sec_keys_t peer_kex;       /**< Bit-map indicating local keys exchanged and keys itself. */
    ble_gap_enc_info_t local_enc_info; /**< LTK, diversifier info. */
    uint16_t           pad;
} bond_context_t;
STATIC_ASSERT(sizeof(bond_context_t) % 4 == 0);

#define DM_GATT_ATTR_SIZE            6                                                   /**< Size of each GATT attribute to be stored persistently. */
#define DM_GATT_CRC_SIZE             2                                                   /**< Size of attribute CRC value. */
#define DM_GATT_ATTR_TOTAL_SIZE      ((DM_GATT_ATTR_SIZE * (DM_GATT_CCCD_COUNT + 1)) + \
                                      DM_GATT_CRC_SIZE)                                  /**< Total size of GATT attributes to be stored including CRC (not word sized).*/
#define DM_GATT_SERVER_ATTR_MAX_SIZE sizeof(uint32_t) *                                \
                                     CEIL_DIV(DM_GATT_ATTR_TOTAL_SIZE, sizeof(uint32_t)) /**< Maximum size of GATT attributes to be stored aligned to word size.*/
typedef struct
{
    uint16_t size;                                     /**< Size of attributes stored. */
    uint8_t  attributes[DM_GATT_SERVER_ATTR_MAX_SIZE]; /**< Array to hold the server attributes. */
    uint16_t pad;
} dm_gatts_context_t;
STATIC_ASSERT(sizeof(dm_gatts_context_t) % 4 == 0);

//////////////////////////////////////////////////////////////////////////
void dm_init( uint8_t bonds_delete );
void dm_ble_evt_handler( ble_evt_t * p_ble_evt );
void dm_paired_data_save_start( void );
void dm_whitelist_create( ble_gap_whitelist_t *p_whitelist );

#endif // DEVICE_MANAGER_H__
