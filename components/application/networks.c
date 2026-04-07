/** @file networks.c
 *  @brief  Network Specific Configurations.
 *  @details The file network.c is a source code file that contains the implementation of the functions related
 *  to network communication. It includes functions for initializing the network, connecting to Wi-Fi or BLE,
 *  handling events related to network connection, and performing tasks related to network communication.
 *  This file is an important component of the overall system, as it handles the communication between the device
 *  and the cloud platform.
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "HA_ble.h"
#include "HA_log.h"
#include "HA_aws.h"
#include "HA_nvs.h"
#include "HA_rtc.h"
#include "HA_wifi.h"
#include "HA_fatfs.h"
#include "HA_utils.h"
#include "HA_indicator.h"
#include "HAnart_config.h"

#include "device.h"
#include "networks.h"
#include "device_config.h"
#include "json_parser.h"

/**
 * @fn void aws_event_handler(HA_aws_event_callback_t aws_event_callback)
 * @brief Handles AWS state and messages received from AWS.
 *
 * @param[in] aws_event_callback This holds the structure that contains the aws states, error codes and aws messages.
 */
void aws_event_handler(HA_aws_event_callback_t aws_event_callback);

void aws_jobs_ota_event_handler(uint8_t state, float firmwareVersion);

/**
 * @fn void wifi_event_handler(connection_state_t state, wifi_t wifi_config)
 * @brief Handles WiFi state and events that occurs over time
 *
 * @param[in] state The WiFi state to handle.
 * @see connection_state_t
 * @param[in] wifi_config The wifi configurations, eg. ssid/password
 * @see wifi_t
 */
void wifi_event_handler(connection_state_t state, wifi_t wifi_config);

/** @brief Tag for Log */
char NETWORKS_TAG[] = "NETWORKS";

/** @brief Variable to Access WiFi Configurations. see wifi_t */
wifi_t wifi = { 0 };
/** @brief Boolean to Check if WiFi is Connected */
bool wifiOnBoardState = false;
/** @brief Task Handler for Network Task */
TaskHandle_t network_handle = NULL;
/** @brief Event Handler for Network Task */
EventGroupHandle_t networkEventGroup;

#ifdef WIFI_REINITIALIZE
uint8_t disconnect_count;

SemaphoreHandle_t wifiSemaphore;

#define WIFI_REINITIALIZATION_COUNT			10
#endif

/** @brief WiFi Connect Bit Variable */
#define BIT_WIFI_CONNECT	( 1 << 0 )
/** @brief WiFi Disconnect Bit Variable */
#define BIT_WIFI_DISCONNECT	( 1 << 1 )
/** @brief AWS Connect Bit Variable */
#define BIT_AWS_CONNECT		( 1 << 2 )
/** @brief AWS Disconnect Bit Variable */
#define BIT_AWS_DISCONNECT	( 1 << 3 )

void wifi_reinitialize(void)
{
#ifdef WIFI_REINITIALIZE
	xSemaphoreTakeRecursive(wifiSemaphore, portMAX_DELAY);
#endif
	HA_wifi_service_deinitialize();
	vTaskDelay(1000 / portTICK_PERIOD_MS);
	HA_wifi_service_initialize(wifi, wifi_event_handler);
#ifdef WIFI_REINITIALIZE
	xSemaphoreGiveRecursive(wifiSemaphore);
#endif
}

/**
 * @fn Network_Task(void *pvParameters)
 * @brief The task that handles network communication for network control
 * 
 * @param pvParameters Parameters to pass to the task.
 * @remark Function does not return anything.
 */
void Network_Task(void *pvParameters)
{
	EventBits_t uxBits;
	const TickType_t xTicksToWait = 100 / portTICK_PERIOD_MS;
	networkEventGroup = xEventGroupCreate();

	while(true)
	{
		uxBits = xEventGroupWaitBits(networkEventGroup,
		BIT_WIFI_CONNECT | BIT_WIFI_DISCONNECT | BIT_AWS_CONNECT | BIT_AWS_DISCONNECT,
		pdTRUE,
		pdFALSE, xTicksToWait);
		if((uxBits & BIT_WIFI_CONNECT) != 0)
		{
			wifiOnBoardState = true;
			xEventGroupClearBits(networkEventGroup, BIT_WIFI_CONNECT);

			if((strcmp(device.wifi.ssid, wifi.ssid) != RET_OK) || (strcmp(device.wifi.psw, wifi.psw) != RET_OK))
			{
				strcpy(device.wifi.ssid, wifi.ssid);
				strcpy(device.wifi.psw, wifi.psw);
				device_config_set(device);
				HA_NVS_Write_String((char*) SSID_STR, device.wifi.ssid);
				HA_NVS_Write_String((char*) PSW_STR, device.wifi.psw);
			}

			HA_aws_config_t aws_config = { 0 };
			HA_get_mac_address_upper_case(aws_config.thingName);
			aws_config.queueSize = 10;
			strcpy(aws_config.hostURL, AWS_MQTT_ENDPOINT_URL);
			snprintf(aws_config.monitorPublish, sizeof(aws_config.monitorPublish), AWS_ENERGY_MONITOR_PUBLISH_TOPIC, device.macAddress);
			snprintf(aws_config.awsPublish, sizeof(aws_config.awsPublish), AWS_MQTT_PUBLISH_TOPIC, device.macAddress);
			snprintf(aws_config.subscribe, sizeof(aws_config.subscribe), AWS_MQTT_SUBSCRIBE_TOPIC, device.macAddress);

			vTaskDelay(5000 / portTICK_PERIOD_MS);
			AWS_IoT_Initialize(aws_config, aws_event_handler, aws_jobs_ota_event_handler);
		}
		if((uxBits & BIT_WIFI_DISCONNECT) != 0)
		{
			wifiOnBoardState = false;
#ifdef WIFI_REINITIALIZE
			if(disconnect_count > WIFI_REINITIALIZATION_COUNT)
			{
				disconnect_count = 0;
				printf("wifi_reinitialize WIFI reconnect\n");
				wifi_reinitialize();
			}
			else
				disconnect_count++;
#endif
			xEventGroupClearBits(networkEventGroup, BIT_WIFI_DISCONNECT);
		}
		if((uxBits & BIT_AWS_CONNECT) != 0)
		{
			wifiOnBoardState = true;
			xEventGroupClearBits(networkEventGroup, BIT_AWS_CONNECT);
			HA_indicator_set_state(HA_DEVICE_CONNECTED_TO_NETWORK);
		}
		if((uxBits & BIT_AWS_DISCONNECT) != 0)
		{
			device.networkState = DEVICE_OFFLINE;
			xEventGroupClearBits(networkEventGroup, BIT_AWS_DISCONNECT);
			if((wifiOnBoardState) && (HA_wifi_service_get_RSSI() != 0))
			{
				xEventGroupSetBits(networkEventGroup, BIT_WIFI_CONNECT);
			}
		}

		vTaskDelay(100 / portTICK_PERIOD_MS);
	}
}

void aws_jobs_ota_event_handler(uint8_t state, float firmwareVersion)
{
	switch(state)
	{
		case AWS_IOT_CREATE_OTA_JOB:
		break;

		case AWS_IOT_OTA_JOB_STARTED:
		{
			Device_OTA_Event_Handler(DEVICE_OTA_STARTED, firmwareVersion);
		}
		break;

		case AWS_IOT_OTA_JOB_FINISHED:
		{
			Device_OTA_Event_Handler(DEVICE_OTA_FINISHED, firmwareVersion);
		}
		break;

		case AWS_IOT_OTA_JOB_FAILED:
		{
			Device_OTA_Event_Handler(DEVICE_OTA_FAILED, firmwareVersion);
		}
		break;
	}
}
/**************************************************************************************************
 *  @brief AWS event handler for Network Task.
 **************************************************************************************************/
void aws_event_handler(HA_aws_event_callback_t aws_event_callback)
{
	switch(aws_event_callback.state)
	{
		case AWS_IOT_UNCONFIGURED:
		case AWS_IOT_DOWNLOAD_CERTIFICATE:
		case AWS_IOT_START:
		break;

		case AWS_IOT_DISCONNECTED:
		case AWS_IOT_RECONNECT:
		{
			device.networkState = DEVICE_OFFLINE;
			HA_indicator_set_state(HA_DEVICE_CONNECTING_TO_NETWORK);
		}
		break;

		case AWS_IOT_CONNECTED:
		break;

		case AWS_IOT_RUNNING:
		{
			if((strcmp(aws_event_callback.message, "") != RET_OK) && (aws_event_callback.length != 0))
			{
				JSON_Parse_Request_Message(aws_event_callback.message, aws_event_callback.length);
				if(HA_indicator_get_state() < HA_DEVICE_OTA_UPDATE)
				{
					device.networkState = DEVICE_ONLINE;
					HA_indicator_set_state(HA_DEVICE_CONNECTED_TO_NETWORK);
				}
			}
			else
			{
				device.networkState = DEVICE_ONLINE;
				HA_indicator_set_state(HA_DEVICE_CONNECTED_TO_NETWORK);
				Device_Report_All_Endpoints();
				xEventGroupSetBits(networkEventGroup, BIT_AWS_CONNECT);
			}
		}
		break;
	}
}
/**
 * @fn wifi_event_handler(connection_state_t state, wifi_t wifi_config)
 * @brief Handles Wi-Fi connection events.
 *
 * This function is called when there is a change in Wi-Fi connection state.
 *
 * @param[in] state The new connection state.see connection_state_t
 * @param[in] wifi_config The Wi-Fi configuration information. see wifi_t
 *
 * @remark Function does not return anything.
 */
void wifi_event_handler(connection_state_t state, wifi_t wifi_config)
{
	switch(state)
	{
		case WIFI_CONNECTED:
		{
			log_info(NETWORKS_TAG, "%s : WIFI_CONNECTED : ssid : %s", __func__, wifi_config.ssid);
			strcpy(wifi.ssid, wifi_config.ssid);
			strcpy(wifi.psw, wifi_config.psw);
			HA_RTC_initialize();
			wifiOnBoardState = true;
			xEventGroupSetBits(networkEventGroup, BIT_WIFI_CONNECT);
		}
		break;

		case WIFI_DISCONNECTED:
		{
			HA_indicator_set_state(DEVICE_CONNECTING_TO_NETWORK);
			xEventGroupSetBits(networkEventGroup, BIT_WIFI_DISCONNECT);
		}
		break;

		case WIFI_CONNECTION_STARTED:
		{
			wifiOnBoardState = false;
			HA_indicator_set_state(DEVICE_CONNECTING_TO_NETWORK);
		}
		break;

		default:
		break;
	}
}

/**
 * @fn ble_gatt_event_handler(wifi_nw_config_t *wifi_nw_config)
 * @brief Handles BLE GATT events.
 *
 * This function is called when there is a GATT event in the BLE connection.
 *
 * @param wifi_nw_config The Wi-Fi network configuration. see wifi_nw_config_t
 *
 * @remark Function does not return anything.
 */
void ble_gatt_event_handler(wifi_nw_config_t *wifi_nw_config)
{
	switch(wifi_nw_config->state)
	{
		case CALLBACK_BLE_CONNECTED:
		{
			wifiOnBoardState = false;
			HA_indicator_set_state(DEVICE_CONNECTING_TO_NETWORK);
		}
		break;

		case CALLBACK_BLE_DISCONNECTED:
		{
			if((strlen(device.wifi.ssid) > 0) && (strlen(device.wifi.psw) > 0))
			{
				if(device.networkState == DEVICE_ONLINE)
				{
					HA_indicator_set_state(DEVICE_CONNECTED_TO_NETWORK);
				}
			}
			else
			{
				HA_indicator_set_state(DEVICE_UNCONFIGURED_RESET);
			}
		}
		break;

		case CALLBACK_CONNECT_WIFI:
		{
			log_info(NETWORKS_TAG, "%s : CALLBACK_CONNECT_WIFI ssid : %s", __func__, wifi_nw_config->ssid);
			log_info(NETWORKS_TAG, "%s : CALLBACK_CONNECT_WIFI psw : %s", __func__, wifi_nw_config->psw);

			wifiOnBoardState = false;
			device.networkState = DEVICE_OFFLINE;
//			AWS_IoT_Deinitialize(AWS_IOT_UNCONFIGURED);
			HA_wifi_service_deinitialize();

			memset(&wifi, 0, sizeof(wifi));
			wifi.mode = MODE_STA;
			wifi.storage = RAM;
			strcpy(wifi.ssid, wifi_nw_config->ssid);
			strcpy(wifi.psw, wifi_nw_config->psw);
			HA_wifi_service_initialize(wifi, wifi_event_handler);
			HA_indicator_set_state(DEVICE_CONNECTING_TO_NETWORK);
		}
		break;

		case CALLBACK_GET_WIFI_STATE:
		{
			wifi_nw_config->onboard_state = wifiOnBoardState;
		}
		break;

		default:
		break;
	}
}
/**************************************************************************************************
 *  @brief Get RSSI value of WiFi Connection.
 **************************************************************************************************/
int Network_Get_RSSI(void)
{
	return HA_wifi_service_get_RSSI();
}

/**************************************************************************************************
 *  @brief Initialize Network Bluetooth Configurations.
 **************************************************************************************************/
int Network_BLE_Initialize(void)
{
	ble_gatt_t ble_config = { 0 };
	memset(&ble_config, 0, sizeof(ble_gatt_t));
	ble_config.mode = BT_MODE_BLE;
	HA_get_mac_address_upper_case(ble_config.mac_address);
	return HA_bluetooth_service_initialize(ble_config, ble_gatt_event_handler);
}

/**************************************************************************************************
 *  @brief De-Initialize Network Bluetooth Configurations.
 **************************************************************************************************/
int Network_BLE_Deinitialize(void)
{
	return HA_bluetooth_service_deinitialize();
}

/**************************************************************************************************
 *  @brief Initialize Network Configurations.
 **************************************************************************************************/
void Network_Initialize(void)
{
#ifdef WIFI_REINITIALIZE
	wifiSemaphore = xSemaphoreCreateRecursiveMutex();
#endif
	xTaskCreate(Network_Task, "network_task", (1024 * 12), NULL, 10, &network_handle);
	if((strlen(device.wifi.ssid) > 0) && (strlen(device.wifi.psw) > 0))
	{
		memset(&wifi, 0, sizeof(wifi));
		wifi.mode = MODE_STA;
		wifi.storage = RAM;
		strcpy(wifi.ssid, device.wifi.ssid);
		strcpy(wifi.psw, device.wifi.psw);
		HA_wifi_service_initialize(wifi, wifi_event_handler);
	}

	Network_BLE_Initialize();
}

/**************************************************************************************************
 *  @brief Set Log Level of Print Statements
 **************************************************************************************************/
void Network_Set_Log_Level(uint8_t level)
{
	esp_log_level_set(NETWORKS_TAG, level);
}
