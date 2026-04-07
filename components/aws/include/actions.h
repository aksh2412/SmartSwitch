/** @file actions.h
 *  @brief  Device/Endpoint Request Action Information.
 *  @details Includes functions related to Request Action on Device/Endpoint.
 */
#ifndef ACTIONS_H
#define ACTIONS_H

#include "device_type.h"
#include "request_types.h"

/** @fn int Action_Device_Delete(delete_t *request)
 *  @brief Smart Device Delete Action  . (ESP32)
 *  @param request is a structure pointer. 
 *  @see delete_t
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Action_Device_Delete(delete_t *request);

/**
 * @fn int Action_Device_Control(request_t *request);
 * @brief Controls the specified device based on the request parameters.
 *
 * This function receives a request structure containing the necessary information to control the device. The request type
 * determines the action to be performed, and the request data specifies the parameters for the action. The function returns
 * an error code if the request is invalid or if the device cannot be controlled for some reason.
 *
 * @param request Pointer to the request structure.
 * @see request_t
 * @return int Error code, where 0 indicates success and non-zero values indicate an error.
 */
int Action_Device_Control(request_t *request);

/** @fn int Action_Device_Remove(remove_t *remove)
 *  @brief Smart Device Remove Request Action . (ESP32)
 *
 *  @param remove is a structure pointer. 
 *  @see remove_t
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Action_Device_Remove(remove_t *remove);

/** @fn int Action_Device_Replace(replace_t *replace)
 *  @brief Smart Device Replace Request Action . (ESP32)
 *
 *  @param replace is a Structure pointer. 
 *  @see replace_t
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Action_Device_Replace(replace_t *replace);

/** @fn int Action_Device_State_Change_Report(uint8_t endpoint, ep_state_t state)
 *  @brief Smart Device Endpoint State Change Report Action.
 *
 *  @param endpoint is an integer.
 *  @param state Endpoint structure. 
 *  @see ep_state_t
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Action_Device_State_Change_Report(uint8_t endpoint, ep_state_t state);

/** @fn int Action_Device_Health_Check_Report(char* ssid, int rssi)
 *  @brief Smart Device WiFi Health Check Report Action. (ESP32)
 *
 *  @param ssid is a character pointer.
 *  @param rssi is an integer.
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Action_Device_Health_Check_Report(char *ssid, int rssi);

/** @fn int Action_Device_Reboot_Report(reboot_condition_t condition)
 *  @brief Smart Device Reboot/Restart Report Action. (ESP32)
 *
 *  @param condition is a structure. see reboot_condition_t
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Action_Device_Reboot_Report(reboot_condition_t condition);

/**
 * @fn int Action_Fan_Regulator_Calibration(request_t *request)
 * @brief Performs calibration for the fan regulator device
 *
 * This function performs the calibration for the fan regulator device based on the calibration request received
 * through the input parameter request. The calibration process involves measuring the minimum and maximum duty cycle
 * of the PWM signal required to drive the fan, and calculating the corresponding speed levels for the regulator.
 *
 * @param request Pointer to the request data structure that contains the calibration parameters
 * @return Returns 0 on success, -1 on failure
 */
int Action_Fan_Regulator_Calibration(request_t *request);

/** @fn int Action_Energy_Monitor_Request(request_t *request)
 *  @brief Smart Device Energy Monitoring Action  . (ESP32)
 *
 *  @param request is a structure pointer. 
 *  @see request_t
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Action_Energy_Monitor_Request(request_t *request);

/**
 * @fn int Action_Get_Device_Configuration_Request(request_t *request)
 * @brief Sends a response to a request for device configuration information.
 *
 * This function sends a response to a request for device configuration information made by a user. It takes in a request object
 * that contains information about the request, including the user ID and request ID. The function retrieves the device
 * configuration information and sends it back to the user.
 *
 * @param request A pointer to a request_t struct that contains information about the request for device configuration information.
 * @see request_t
 * @return An integer value indicating the success or failure of the response sending operation.
 */
int Action_Get_Device_Configuration_Request(request_t *request);

/**
 * @brief Sends a response for a calibration request made by a user.
 *
 * This function sends a response to a calibration request made by a user, indicating whether the calibration
 * started or stopped successfully. It takes in a request object that contains information about the calibration
 * request, including the user ID, request ID, and a boolean indicating whether the calibration was completed.
 *
 * @param request A pointer to a request_t struct that contains information about the calibration request.
 *
 * @return An integer value indicating the success or failure of the response sending operation.
 */
int Action_Energy_Monitor_Calibration_Request(request_t *request);

/**
 * @fn int Action_Energy_Monitor_Calibration_Response(char *userId, char *requestId, bool isCalibrationCompleted);
 * @brief Sends a response for a calibration request made by a user.
 *
 * This function sends a response to a calibration request made by a user. It takes in the user ID, request ID,
 * and a boolean indicating whether the calibration was completed.
 *
 * @param userId A string representing the ID of the user who made the calibration request.
 * @param requestId A string representing the ID of the calibration request.
 * @param isCalibrationCompleted A boolean indicating whether the calibration was completed successfully (true) or not (false).
 *
 * @return An integer value indicating the success or failure of the response sending operation.
 */
int Action_Energy_Monitor_Calibration_Response(char *userId, char *requestId, bool isCalibrationCompleted);

/**
 * @fn int Action_Regulator_Calibration_Response(request_t *request)
 * @brief Handles the response for the regulator calibration action.
 *
 * This function receives a request object and sends a response with the calibration status to the server.
 *
 * @param request Pointer to the request object received from the server.
 * @return Returns 0 if the response was successfully sent, otherwise returns -1.
 */
int Action_Regulator_Calibration_Response(request_t *request);

#endif /* ACTIONS_H */

