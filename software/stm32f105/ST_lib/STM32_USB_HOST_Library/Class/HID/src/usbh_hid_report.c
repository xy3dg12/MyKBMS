
/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "usbh_hid_report.h"


/** @addtogroup USBH_LIB
  * @{
  */

/** @addtogroup USBH_CLASS
  * @{
  */

/** @addtogroup USBH_HID_CLASS
  * @{
  */
  
/** @defgroup USBH_HID_MOUSE 
  * @brief    This file includes HID Layer Handlers for USB Host HID class.
  * @{
  */ 

/** @defgroup USBH_HID_MOUSE_Private_TypesDefinitions
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Defines
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBH_HID_MOUSE_Private_FunctionPrototypes
  * @{
  */ 
static void  REPORT_Init (void);
static void  REPORT_Decode(uint8_t *data);
/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Variables
  * @{
  */
#ifdef USB_OTG_HS_INTERNAL_DMA_ENABLED
 #if defined   (__CC_ARM) /*!< ARM Compiler */
  __align(4) 
 #elif defined ( __ICCARM__ ) /*!< IAR Compiler */
  #pragma data_alignment=4
 #elif defined (__GNUC__) /*!< GNU Compiler */
 #pragma pack(4) 
 #elif defined  (__TASKING__) /*!< TASKING Compiler */                           
  __align(4) 
 #endif /* __CC_ARM */
#endif
 
 
HID_cb_TypeDef HID_REPORT_cb = 
{
  REPORT_Init,
  REPORT_Decode,
};
/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Functions
  * @{
  */ 


#define MAKE_U32_LITENDIAN( p8 )        ( ((*((uint8_t *)(p8)+0))<<0 ) + ((*((uint8_t *)(p8)+1))<<8 ) + ((*((uint8_t *)(p8)+2))<<16) + ((*((uint8_t *)(p8)+3))<<24) )
#define MAKE_U16_LITENDIAN( p8 )        ( ((*((uint8_t *)(p8)+0))<<0 ) + ((*((uint8_t *)(p8)+1))<<8 )                                                           )
#define BIT8(x)                 ( (uint8_t )1 << (x) )
#define BM8(f)                  ( BIT8(f)  - 1)

struct hid_item {
    unsigned  format;
    uint8_t      size;
    uint8_t      type;
    uint8_t      tag;
    union {
        uint8_t   u8;
        int8_t   s8;
        uint16_t  u16;
        int16_t  s16;
        uint32_t  u32;
        int32_t  s32;
        uint8_t  *longdata;
    } data;
};

struct hid_global {
    unsigned usage_page;
    int32_t    logical_minimum;
    int32_t    logical_maximum;
    int32_t    physical_minimum;
    int32_t    physical_maximum;
    int32_t    unit_exponent;
    unsigned unit;
    unsigned report_id;
    unsigned report_size;
    unsigned report_count;
};

struct hid_collection {
    unsigned type;
    unsigned usage;
    unsigned level;
};

#define HID_MAX_USAGES          128
#define HID_DEFAULT_NUM_COLLECTIONS 16
struct hid_local {
    unsigned usage[HID_MAX_USAGES]; /* usage array */
    unsigned collection_index[HID_MAX_USAGES]; /* collection index array */
    unsigned usage_index;
    unsigned usage_minimum;
    unsigned delimiter_depth;
    unsigned delimiter_branch;
};


#define HID_GLOBAL_STACK_SIZE 4
#define HID_COLLECTION_STACK_SIZE 4

struct hid_parser {
    struct hid_global     global;
    struct hid_global     global_stack[HID_GLOBAL_STACK_SIZE];
    unsigned              global_stack_ptr;
    struct hid_local      local;
    unsigned              collection_stack[HID_COLLECTION_STACK_SIZE];
    unsigned              collection_stack_ptr;
};

static u32 item_udata(struct hid_item *item)
{
    switch (item->size) {
    case 1: return item->data.u8;
    case 2: return item->data.u16;
    case 4: return item->data.u32;
    }
    return 0;
}

static s32 item_sdata(struct hid_item *item)
{
    switch (item->size) {
    case 1: return item->data.s8;
    case 2: return item->data.s16;
    case 4: return item->data.s32;
    }
    return 0;
}

static int hid_add_usage(struct hid_parser *parser, unsigned usage)
{
    if (parser->local.usage_index >= HID_MAX_USAGES) {
        return -1;
    }
    parser->local.usage[parser->local.usage_index] = usage;
    parser->local.collection_index[parser->local.usage_index] =
        parser->collection_stack_ptr ?
        parser->collection_stack[parser->collection_stack_ptr - 1] : 0;
    parser->local.usage_index++;
    return 0;
}

static int open_collection(struct hid_parser *parser, unsigned type)
{
    return 0;
}
static int close_collection(struct hid_parser *parser)
{
    return 0;
}


#define HID_REPLOG_CNT_MAX  16
static struct  
{
    uint8_t m_u8RepType;
#define MS_PAD          0
#define MS_BTN          1
#define MS_PT_X         3
#define MS_PT_Y         4
#define MS_WHL_Y        5
    uint8_t m_u8RepLen;
} s_stHidRepLog[HID_REPLOG_CNT_MAX];
static uint8_t s_u8HidRepPtr = 0;
static uint8_t s_u8HidRepMsID = 0;

#define HID_GD_X        0x00010030
#define HID_GD_Y        0x00010031
#define HID_GD_WHEEL    0x00010038

#define HID_INPUT_REPORT    0
#define HID_OUTPUT_REPORT   1
#define HID_FEATURE_REPORT  2

#define HID_UP_GENDESK      0x0001
#define HID_UP_BUTTON       0x0009

static int hid_add_field(struct hid_parser *parser, unsigned report_type, unsigned flags)
{
    int i;

    if( report_type == HID_INPUT_REPORT )
    {
        switch( parser->global.usage_page )
        {
        case HID_UP_GENDESK:
            for( i=0; i<(parser->local.usage_index); i++ )
            {
                switch( parser->local.usage[i] )
                {
                case HID_GD_X:
                    s_stHidRepLog[s_u8HidRepPtr].m_u8RepType = MS_PT_X;
                    s_stHidRepLog[s_u8HidRepPtr].m_u8RepLen  = parser->global.report_size;
                    s_u8HidRepPtr ++;
                    break;
                case HID_GD_Y:
                    s_stHidRepLog[s_u8HidRepPtr].m_u8RepType = MS_PT_Y;
                    s_stHidRepLog[s_u8HidRepPtr].m_u8RepLen  = parser->global.report_size;
                    s_u8HidRepPtr ++;
                    break;
                case HID_GD_WHEEL:
                    s_stHidRepLog[s_u8HidRepPtr].m_u8RepType = MS_WHL_Y;
                    s_stHidRepLog[s_u8HidRepPtr].m_u8RepLen  = parser->global.report_size;
                    s_u8HidRepPtr ++;
                    break;
                default:
                    if( s_u8HidRepMsID == parser->global.report_id )
                    {
                        s_stHidRepLog[s_u8HidRepPtr].m_u8RepType = MS_PAD;
                        s_stHidRepLog[s_u8HidRepPtr].m_u8RepLen  = (parser->global.report_size) * (parser->global.report_count);
                        s_u8HidRepPtr ++;
                    }
                    break;
                }
            }
            break;

        case HID_UP_BUTTON:
            if( parser->local.usage[0] != 0 )
            {
                s_stHidRepLog[s_u8HidRepPtr].m_u8RepType = MS_BTN;
                s_stHidRepLog[s_u8HidRepPtr].m_u8RepLen  = parser->global.report_count;
                s_u8HidRepPtr ++;

                if( s_u8HidRepMsID == 0 )
                {
                    s_u8HidRepMsID = parser->global.report_id;
                }
            }
            else
            {
                s_stHidRepLog[s_u8HidRepPtr].m_u8RepType = MS_PAD;
                s_stHidRepLog[s_u8HidRepPtr].m_u8RepLen  = (parser->global.report_size) * (parser->global.report_count);
                s_u8HidRepPtr ++;
            }
            break;

        default:
            if( s_u8HidRepMsID == parser->global.report_id )
            {
                s_stHidRepLog[s_u8HidRepPtr].m_u8RepType = MS_PAD;
                s_stHidRepLog[s_u8HidRepPtr].m_u8RepLen  = (parser->global.report_size) * (parser->global.report_count);
                s_u8HidRepPtr ++;
            }
            break;        
        }
    }
    return 0;
}

#define HID_MAIN_ITEM_TAG_INPUT         8
#define HID_MAIN_ITEM_TAG_OUTPUT        9
#define HID_MAIN_ITEM_TAG_FEATURE       11
#define HID_MAIN_ITEM_TAG_BEGIN_COLLECTION  10
#define HID_MAIN_ITEM_TAG_END_COLLECTION    12
static int hid_parser_main(struct hid_parser *parser, struct hid_item *item)
{
    uint32_t data;
    int ret = 0;

    data = item_udata(item);

    switch (item->tag) {
    case HID_MAIN_ITEM_TAG_BEGIN_COLLECTION:
        ret = open_collection(parser, data & 0xff);
        break;
    case HID_MAIN_ITEM_TAG_END_COLLECTION:
        ret = close_collection(parser);
        break;
    case HID_MAIN_ITEM_TAG_INPUT:
        ret = hid_add_field(parser, HID_INPUT_REPORT, data);
        break;
    case HID_MAIN_ITEM_TAG_OUTPUT:
        ret = hid_add_field(parser, HID_OUTPUT_REPORT, data);
        break;
    case HID_MAIN_ITEM_TAG_FEATURE:
        ret = hid_add_field(parser, HID_FEATURE_REPORT, data);
        break;
    default:
        ret = 0;
    }

    memset(&parser->local, 0, sizeof(parser->local));   /* Reset the local parser environment */

    return ret;
}

#define HID_GLOBAL_ITEM_TAG_USAGE_PAGE      0
#define HID_GLOBAL_ITEM_TAG_LOGICAL_MINIMUM 1
#define HID_GLOBAL_ITEM_TAG_LOGICAL_MAXIMUM 2
#define HID_GLOBAL_ITEM_TAG_PHYSICAL_MINIMUM    3
#define HID_GLOBAL_ITEM_TAG_PHYSICAL_MAXIMUM    4
#define HID_GLOBAL_ITEM_TAG_UNIT_EXPONENT   5
#define HID_GLOBAL_ITEM_TAG_UNIT        6
#define HID_GLOBAL_ITEM_TAG_REPORT_SIZE     7
#define HID_GLOBAL_ITEM_TAG_REPORT_ID       8
#define HID_GLOBAL_ITEM_TAG_REPORT_COUNT    9
#define HID_GLOBAL_ITEM_TAG_PUSH        10
#define HID_GLOBAL_ITEM_TAG_POP         11
static int hid_parser_global(struct hid_parser *parser, struct hid_item *item)
{
    switch (item->tag) {
    case HID_GLOBAL_ITEM_TAG_PUSH:

        if (parser->global_stack_ptr == HID_GLOBAL_STACK_SIZE) {
            return -1;
        }

        memcpy(parser->global_stack + parser->global_stack_ptr++,
            &parser->global, sizeof(struct hid_global));
        return 0;

    case HID_GLOBAL_ITEM_TAG_POP:

        if (!parser->global_stack_ptr) {
            return -1;
        }

        memcpy(&parser->global, parser->global_stack +
            --parser->global_stack_ptr, sizeof(struct hid_global));
        return 0;

    case HID_GLOBAL_ITEM_TAG_USAGE_PAGE:
        parser->global.usage_page = item_udata(item);
        return 0;

    case HID_GLOBAL_ITEM_TAG_LOGICAL_MINIMUM:
        parser->global.logical_minimum = item_sdata(item);
        return 0;

    case HID_GLOBAL_ITEM_TAG_LOGICAL_MAXIMUM:
        if (parser->global.logical_minimum < 0)
            parser->global.logical_maximum = item_sdata(item);
        else
            parser->global.logical_maximum = item_udata(item);
        return 0;

    case HID_GLOBAL_ITEM_TAG_PHYSICAL_MINIMUM:
        parser->global.physical_minimum = item_sdata(item);
        return 0;

    case HID_GLOBAL_ITEM_TAG_PHYSICAL_MAXIMUM:
        if (parser->global.physical_minimum < 0)
            parser->global.physical_maximum = item_sdata(item);
        else
            parser->global.physical_maximum = item_udata(item);
        return 0;

    case HID_GLOBAL_ITEM_TAG_UNIT_EXPONENT:
        parser->global.unit_exponent = item_sdata(item);
        return 0;

    case HID_GLOBAL_ITEM_TAG_UNIT:
        parser->global.unit = item_udata(item);
        return 0;

    case HID_GLOBAL_ITEM_TAG_REPORT_SIZE:
        parser->global.report_size = item_udata(item);
        if (parser->global.report_size > 32) {
            return -1;
        }
        return 0;

    case HID_GLOBAL_ITEM_TAG_REPORT_COUNT:
        parser->global.report_count = item_udata(item);
        if (parser->global.report_count > HID_MAX_USAGES) {
            return -1;
        }
        return 0;

    case HID_GLOBAL_ITEM_TAG_REPORT_ID:
        parser->global.report_id = item_udata(item);
        if (parser->global.report_id == 0) {
            return -1;
        }
        return 0;

    default:
        return -1;
    }
}

#define HID_LOCAL_ITEM_TAG_USAGE        0
#define HID_LOCAL_ITEM_TAG_USAGE_MINIMUM    1
#define HID_LOCAL_ITEM_TAG_USAGE_MAXIMUM    2
#define HID_LOCAL_ITEM_TAG_DESIGNATOR_INDEX 3
#define HID_LOCAL_ITEM_TAG_DESIGNATOR_MINIMUM   4
#define HID_LOCAL_ITEM_TAG_DESIGNATOR_MAXIMUM   5
#define HID_LOCAL_ITEM_TAG_STRING_INDEX     7
#define HID_LOCAL_ITEM_TAG_STRING_MINIMUM   8
#define HID_LOCAL_ITEM_TAG_STRING_MAXIMUM   9
#define HID_LOCAL_ITEM_TAG_DELIMITER        10
static int hid_parser_local(struct hid_parser *parser, struct hid_item *item)
{
    uint32_t data;
    unsigned n;

    if (item->size == 0) {
        return -1;
    }

    data = item_udata(item);

    switch (item->tag) {
    case HID_LOCAL_ITEM_TAG_DELIMITER:

        if (data) {
            /*
             * We treat items before the first delimiter
             * as global to all usage sets (branch 0).
             * In the moment we process only these global
             * items and the first delimiter set.
             */
            if (parser->local.delimiter_depth != 0) {
                return -1;
            }
            parser->local.delimiter_depth++;
            parser->local.delimiter_branch++;
        } else {
            if (parser->local.delimiter_depth < 1) {
                return -1;
            }
            parser->local.delimiter_depth--;
        }
        return 1;

    case HID_LOCAL_ITEM_TAG_USAGE:

        if (parser->local.delimiter_branch > 1) {
            return 0;
        }

        if (item->size <= 2)
            data = (parser->global.usage_page << 16) + data;

        return hid_add_usage(parser, data);

    case HID_LOCAL_ITEM_TAG_USAGE_MINIMUM:

        if (parser->local.delimiter_branch > 1) {
            return 0;
        }

        if (item->size <= 2)
            data = (parser->global.usage_page << 16) + data;

        parser->local.usage_minimum = data;
        return 0;

    case HID_LOCAL_ITEM_TAG_USAGE_MAXIMUM:

        if (parser->local.delimiter_branch > 1) {
            return 0;
        }

        if (item->size <= 2)
            data = (parser->global.usage_page << 16) + data;

        for (n = parser->local.usage_minimum; n <= data; n++)
            if (hid_add_usage(parser, n)) {
                return -1;
            }
        return 0;

    default:

        return 0;
    }
    return 0;
}
static int hid_parser_reserved(struct hid_parser *parser, struct hid_item *item)
{
    return 0;
}

#define HID_ITEM_FORMAT_SHORT   0
#define HID_ITEM_FORMAT_LONG    1
#define HID_ITEM_TAG_LONG   15
static u8 *fetch_item(uint8_t *start, uint8_t *end, struct hid_item *item)
{
    u8 b;

    if ((end - start) <= 0)
        return NULL;

    b = *start++;

    item->type = (b >> 2) & 3;
    item->tag  = (b >> 4) & 15;

    if (item->tag == HID_ITEM_TAG_LONG) {

        item->format = HID_ITEM_FORMAT_LONG;

        if ((end - start) < 2)
            return NULL;

        item->size = *start++;
        item->tag  = *start++;

        if ((end - start) < item->size)
            return NULL;

        item->data.longdata = start;
        start += item->size;
        return start;
    }

    item->format = HID_ITEM_FORMAT_SHORT;
    item->size = b & 3;

    switch (item->size) {
    case 0:
        return start;

    case 1:
        if ((end - start) < 1)
            return NULL;
        item->data.u8 = *start++;
        return start;

    case 2:
        if ((end - start) < 2)
            return NULL;
        item->data.u16 = MAKE_U16_LITENDIAN(start);
        start = start + 2;
        return start;

    case 3:
        item->size++;
        if ((end - start) < 4)
            return NULL;
        item->data.u32 = MAKE_U32_LITENDIAN(start);
        start = start + 4;
        return start;
    }

    return NULL;
}

//////////////////////////////////////////////////////////////////////////
int hid_parse_report( uint8_t *start, unsigned size)
{
    struct hid_parser parser;
    struct hid_item item;
    uint8_t *end;
    int ret;
    static int (*dispatch_type[])(struct hid_parser *parser, struct hid_item *item) = {
        hid_parser_main,
        hid_parser_global,
        hid_parser_local,
        hid_parser_reserved
    };

    s_u8HidRepMsID = 0;
    s_u8HidRepPtr  = 0;
    memset( s_stHidRepLog, 0x00, sizeof(s_stHidRepLog) );

    memset(&parser, 0, sizeof(struct hid_parser));

    end = start + size;
    ret = -1;
    while ((start = fetch_item(start, end, &item)) != NULL) {

        if (item.format != HID_ITEM_FORMAT_SHORT) {
            goto err;
        }

        if (dispatch_type[item.type](&parser, &item)) {
            goto err;
        }

        if (start == end) {
            if (parser.collection_stack_ptr) {
                goto err;
            }
            if (parser.local.delimiter_depth) {
                goto err;
            }

            if( s_u8HidRepMsID == 0)
            {
                return -1;
            }

            return 0;
        }
    }

err:
    return ret;
}

uint32_t get_bits( uint8_t *pu8Start, uint32_t u32Pos, uint32_t u32Len )
{
    uint8_t au8Ret[4];
    uint32_t u32RetPtr = 0;

    memset( au8Ret, 0x00, sizeof(au8Ret) );

    pu8Start += u32Pos / 8;
    u32Pos   %= 8;

    while( u32Len >= 8 )
    {
        au8Ret[u32RetPtr]  = ((*pu8Start++) >>    u32Pos ) & BM8(8-u32Pos);
        au8Ret[u32RetPtr] |= ((*pu8Start)   << (8-u32Pos));

        u32RetPtr ++;
        u32Len -= 8;
    }

    if( u32Len )
    {
        au8Ret[u32RetPtr] = ((*pu8Start) >> u32Pos) & BM8(u32Len);
    }

    return MAKE_U32_LITENDIAN( au8Ret );
}

/**
* @brief  MOUSE_Init
*         Init Mouse State.
* @param  None
* @retval None
*/
static void  REPORT_Init ( void)
{
    /* Call User Init*/
    USR_REPORT_Init();
}

/**
* @brief  MOUSE_Decode
*         Decode Mouse data
* @param  data : Pointer to Mouse HID data buffer
* @retval None
*/
static void  REPORT_Decode(uint8_t *data)
{
    int i;
    uint32_t u32BitPos;
    uint8_t  au8SendBuf[4];
    int32_t  i32Temp;

    memset( au8SendBuf, 0x00, sizeof(au8SendBuf) );

    if( (*data) == s_u8HidRepMsID )
    {
        data ++;       // to rep data
        u32BitPos = 0;
        for( i=0; i<HID_REPLOG_CNT_MAX; i++ )
        {
            if( s_stHidRepLog[i].m_u8RepLen == 0 )
            {
                break;
            }

            i32Temp = get_bits( data, u32BitPos, s_stHidRepLog[i].m_u8RepLen );
            u32BitPos += s_stHidRepLog[i].m_u8RepLen;
            switch( s_stHidRepLog[i].m_u8RepType )
            {
            case MS_BTN  :
                au8SendBuf[0] = i32Temp & 0xff;
                break;
            case MS_PT_X :
                au8SendBuf[1] = i32Temp & 0xff;
                break;
            case MS_PT_Y :
                au8SendBuf[2] = i32Temp & 0xff;
                break;
            case MS_WHL_Y:
                au8SendBuf[3] = i32Temp & 0xff;
                break;
            case MS_PAD  :
            default:
                break;
            }
        }
    }

    USR_REPORT_ProcessData(au8SendBuf);
}
/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */

/**
  * @}
  */

int  REPORT_RepDecode(uint8_t *data, uint32_t len)
{
    return hid_parse_report( data, len );
}

/**
  * @}
  */
/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
