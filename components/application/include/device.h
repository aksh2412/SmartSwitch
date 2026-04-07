/** @file device.h
 * @brief Device specific information.
 * @details device.h is a header file in a C/C++ project that defines the data structure and related functions
 *  for representing and manipulating a device. It contains declarations for functions such as device initialization,
 *  device configuration, and device deletion. The header file also includes a typedef for the device_t struct,
 *  which represents the device object. Additionally, it may contain definitions for constants related to device
 *  properties, as well as function prototypes for accessing and manipulating these properties.
 */

#ifndef DEVICE_H_
#define DEVICE_H_
#include "sirius_5s_classic.h"

#include "request_types.h"

/** @var device_t device
 *  @brief Variable to access device information. see device_t
 */
extern device_t device;

/** @enum request_type_t
 *  @brief Device Request Types.
 */
typedef enum
{
	SYSTEM_CONTROL, /**< 0 - System Control Request */
	MANUAL_CONTROL, /**< 1 - Mnaual Control Request */
	AWS_CONTROL, /**< 2 - Aws Control Request */
	REGULATOR_CONTROL, /**< 3 - Fan Regulator Request */
} request_type_t;

/** @enum request_action_t
 *  @brief Device Action Control States.
 */
typedef enum
{
	POWER_CONTROL, /**< 0 - Power Control */
	LEVEL_CONTROL /**< 1 - Level Control */
} request_action_t;

/**
 * @fn void Device_Delete(void)
 * @brief Deletes the current device and all associated data.
 *
 * This function deletes the current device and all associated data, endpoint configurations. 
 * Once the device is deleted, it cannot be recovered and all associated data will be lost. 
 * Use this function with caution.
 * 
 * @remark Function does not have any input parameters and does not return anything.
 */
void Device_Delete(void);

/**
 * @fn int Device_Initialize(void)
 * @brief Initializes the device and all of its components
 *
 * This function initializes the device and all of its components. It should be called before
 * any other functions that interact with the device or its components. If initialization is
 * successful, the function returns 0. If an error occurs during initialization, a negative error
 * code is returned.
 *
 * @return 0 if successful, negative error code otherwise
 *
 * @remark Function does not have any input parameters.
 */
int Device_Initialize(void);

/**
 * @fn void Device_State_Restore(void)
 * @brief Restores the device state to the last saved state.
 *
 * This function restores the device state to the last saved state. This can be used to recover
 * device state information after a reboot or a power failure.
 * 
 * @remark Function does not have any input parameters and does not return anything.
 */
void Device_State_Restore(void);

/**
 * @fn void Device_Report_All_Endpoints(void)
 * @brief Reports all endpoints for the device.
 *
 * This function reports all endpoints for the device. The endpoint information is retrieved from
 * the device configuration and is reported using a standard format.
 * 
 * @remark Function does not have any input parameters and does not return anything.
 */
void Device_Report_All_Endpoints(void);

/**
 * @fn void Device_OTA_Event_Handler(device_ota_state_t ota_state, float firmwareVersion)
 * @brief Handles an OTA event for the device.
 *
 * This function handles an OTA event for the device. The OTA state is passed as a parameter to the
 * function, and the appropriate actions are taken based on the OTA state. This function should be
 * called from the device's main event loop.
 *
 * @param[in] ota_state The current OTA state of the device.
 * @remark Function does not return anything.
 */
void Device_OTA_Event_Handler(device_ota_state_t ota_state, float firmwareVersion);

/**
 * @fn int Device_Remove_Replace(uint8_t endpointId, bool isConfigured)
 * @brief Removes or replaces an endpoint
 *
 * @param endpointId ID of the endpoint to remove or replace
 * @param isConfigured true if endpoint is configured, otherwise false
 * @return 0 if successful, otherwise -1
 */
int Device_Remove_Replace(uint8_t endpointId, bool isConfigured);

/**
 * @fn int Device_Power_State_Control(uint8_t endpointId, uint8_t state, request_type_t request_type)
 * @brief Controls the power state of an endpoint
 *
 * @param endpointId ID of the endpoint to control
 * @param state power state to set (ON, OFF)
 * @param request_type type of request. see request_type_t
 * @return 0 if successful, otherwise -1
 */
int Device_Power_State_Control(uint8_t endpointId, uint8_t state, request_type_t request_type);

/**
 * @fn int Device_Level_Control (uint8_t endpointId, uint8_t level, uint8_t time, request_type_t request_type)
 * @brief Controls the power state of an endpoint
 *
 * @param endpointId ID of the endpoint to control
 * @param level an integer to store the level to set
 * @param time  an integer to store the time in which the level is to be set
 * @param request_type type of request. see request_type_t
 * @return 0 if successful, otherwise -1
 */
int Device_Level_Control(uint8_t endpointId, uint8_t level, uint8_t time, request_type_t request_type);

#endif	/* DEVICE_H_ */
