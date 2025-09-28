/*
 * usb_app.c
 *
 *  Created on: 2024年3月8日
 *      Author: chaoz13
 */


#include "../../../../source/usb/usb_app.h"

#include "hc32_ll_def.h"
#include "usb_app.h"

#include "../../../../source/usb/usb_dev_desc.h"
#include "../../../../source/usb/usb_dev_user.h"
#include "../../../../source/usb/usb_device_lib/device_class/single_cdc/usb_dev_cdc_class.h"
#include "userdefine.h"




usb_core_instance  usb_dev;


void usb_app_init(void)
{
    stc_usb_port_identify stcPortIdentify;
    stcPortIdentify.u8CoreID = USBFS_CORE_ID;
    usb_dev_init(&usb_dev, &stcPortIdentify, &user_desc, &class_cdc_cbk, &user_cb);
}










