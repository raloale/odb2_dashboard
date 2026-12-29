
#include "app_nvs.h"
#include <nvs.h>
#include <nvs_flash.h>
#include "trace.h"
#include "systemPort.h"

#define NVS_DEBUG   4

#define MY_NAME_SPACES_       "nvs"

#define NVS_DEBUG_NAME        "debug"
#define NVS_FACTORY_SERIAL    "SERIALNUM"

int8_t nvs_Init(void)
{
    // Initialize NVS
    esp_err_t err = nvs_flash_init();
    if ( err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS partition was truncated and needs to be erased
        // Retry nvs_flash_init

	    TRACE(NVS_DEBUG, "NVS formated\n\r");
        return nvs_Format();
    }
    //ESP_ERROR_CHECK( err );
    return 0;
}

int8_t nvs_Format(void)
{
    esp_err_t err;
    err = nvs_flash_erase();
    if(err != ESP_OK)
        return -1;
    err = nvs_flash_init();
    if(err != ESP_OK)
        return -2;
    return 0;
}


int8_t nvs_ReadDebug(uint16_t *debug)
{
    int8_t res;
    //TRACE(NVS_DEBUG,"Opening Non-Volatile NVS (NVS) handle...\r\n");
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(MY_NAME_SPACES_, NVS_READWRITE, &my_handle);
    *debug = 0;
    if (err != ESP_OK) {
       TRACE(NVS_DEBUG,"nvs_ReadDebug. Error (%s) opening NVS handle!\n", esp_err_to_name(err));
       return -1;
    } else {
         //TRACE(NVS_DEBUG,"Reading variables from NVS ...\r\n");
        err = nvs_get_u16(my_handle, NVS_DEBUG_NAME, debug);
        switch (err) {
            case ESP_OK:
                //TRACE(NVS_DEBUG,"Done\n");
                res =  0;
                break;
            case ESP_ERR_NVS_NOT_FOUND:
                TRACE(NVS_DEBUG,"nvs_ReadDebug.The value (debug) is not initialized yet!\n");
                //err = nvs_set_u16(my_handle, NVS_DEBUG_NAME, 0);
                res =  -3;
                break;
            default :
                TRACE(NVS_DEBUG,"nvs_ReadDebug. Error (%s) reading!\n", esp_err_to_name(err));
                res = -2;
                break;
        }
    }
    // Commit written value.
    // After setting any values, nvs_commit() must be called to ensure changes are written
    // to flash NVS. Implementations may write to NVS at other times,
    // but this is not guaranteed.
    //TRACE(NVS_DEBUG,"Committing updates in NVS ... ");
    err = nvs_commit(my_handle);
    //TRACE(NVS_DEBUG,(err != ESP_OK) ? "Failed!\n" : "Done\n");

    // Close
    nvs_close(my_handle);
    return res;
}


int8_t nvs_WriteDebug(uint16_t debug)
{
    //TRACE(NVS_DEBUG,"Opening Non-Volatile NVS (NVS) handle... ");
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(MY_NAME_SPACES_, NVS_READWRITE, &my_handle);
    if (err != ESP_OK) {
        TRACE(NVS_DEBUG,"nvs_WriteDebug.Error (%s) opening NVS handle!\n", esp_err_to_name(err));
    } else {
        // Write
        //TRACE(NVS_DEBUG,"Updating variables in NVS ... ");
        err = nvs_set_u16(my_handle, NVS_DEBUG_NAME, debug);
        // Commit written value.
        // After setting any values, nvs_commit() must be called to ensure changes are written
        // to flash NVS. Implementations may write to NVS at other times,
        // but this is not guaranteed.
        //TRACE(NVS_DEBUG,"Committing updates in NVS ... ");
        err = nvs_commit(my_handle);
        //TRACE(NVS_DEBUG,(err != ESP_OK) ? "Failed!\n" : "Done\n");

        // Close
        nvs_close(my_handle);
        return 0;
    }
    return -1;
}

int8_t nvs_ReadSerialNumber(uint32_t *serial_number){
    int8_t res;
	nvs_handle_t my_handle;
	esp_err_t err = nvs_open(MY_NAME_SPACES_, NVS_READONLY, &my_handle);
    *serial_number = 0;
	if (err != ESP_OK) {
		TRACE(NVS_DEBUG,"nvs_ReadSerialNumber. Error (%s) opening NVS handle!\n", esp_err_to_name(err));
		return -1;
	} else {
		err = nvs_get_u32(my_handle, NVS_FACTORY_SERIAL, serial_number);
        switch (err) {
            case ESP_OK:
                //TRACE(NVS_DEBUG,"Done\n");
                res =  0;
                break;
            case ESP_ERR_NVS_NOT_FOUND:
                TRACE(NVS_DEBUG,"nvs_ReadSerialNumber.The value (debug) is not initialized yet!\n");
                //err = nvs_set_u32(my_handle, NVS_LASTUPDATE_NAME, 0);
                res =  -3;
                break;
            default :
                TRACE(NVS_DEBUG,"nvs_ReadSerialNumber. Error (%s) reading!\n", esp_err_to_name(err));
                res = -2;
                break;
        }
    }

    err = nvs_commit(my_handle);
    nvs_close(my_handle);
    return res;

}

int8_t nvs_WriteSerialNumber(uint32_t serial_number){
    nvs_handle_t my_handle;

	esp_err_t err = nvs_open(MY_NAME_SPACES_, NVS_READWRITE, &my_handle);
	if (err != ESP_OK) {
		TRACE(NVS_DEBUG,"nvs_WriteSerialNumber. Error (%s) opening NVS handle!\n", esp_err_to_name(err));
		return -1;
	} else {
		// Write
		err = nvs_set_u32(my_handle, NVS_FACTORY_SERIAL, serial_number);
		// Commit written value.
		err = nvs_commit(my_handle);
		nvs_close(my_handle);
		if(err == ESP_OK)
			return 0;
		return -2;
	}
}
