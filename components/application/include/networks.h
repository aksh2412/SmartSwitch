/** @file networks.h
 *  @brief  Network Specific Configurations.
 *  @details The network.h file is a header file that contains the function prototypes and data structures for
 *  network-related operations in a software system. It provides the functions and data types necessary for establishing
 *  and managing network connections, as well as sending and receiving data over the network. The functions and
 *  data structures defined in this file are used by other parts of the software system that require network functionality,
 *  such as web servers, clients, or applications that communicate over a network.
 */
#ifndef _NETWORKS_H_
#define _NETWORKS_H_

#ifdef __cplusplus
extern "C"
{
#endif

/** @fn void Network_Initialize(void)
 *  @brief Initialize wifi and bluetooth network configurations.
 *  @details In this function we start a network task that continuously monitors the network connection.
 *  We also initialize the wifi and bluetooth services
 * 
 *  @remark Function does not have any input parameters and does not return anything.
 */
void Network_Initialize(void);

/** @fn int Network_BLE_Initialize(void)
 *  @brief Initialize Network Bluetooth Services and Configurations.
 *  @remark Function does not have any input parameters.
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Network_BLE_Initialize(void);

/** @fn int Network_BLE_Deinitialize(void)
 *  @brief De-Initialize network bluetooth configurations and services
 *  @remark Function does not have any input parameters.
 *  @return ret is integer. (RET_FAIL | RET_OK).
 */
int Network_BLE_Deinitialize(void);

/** @fn void Network_Set_Log_Level(uint8_t level)
 *  @brief Set log level of print statements.
 *  @param level is an integer.
 *  @remark Function does not return anything.
 */
void Network_Set_Log_Level(uint8_t level);

/** @fn void delete_wifi_config_files(void)
 *  @brief Delete wifi configuration files.
 *  @remark Function does not have any input parameters and does not return anything.
 */
void delete_wifi_config_files(void);

/** @fn int Network_Get_RSSI(void)
 *  @brief Get rssi value of wiFi connection.
 *  @remark Function does not have any input parameters.
 *  @return the rssi value
 */
int Network_Get_RSSI(void);

#ifdef __cplusplus
}
#endif

#endif /* _NETWORKS_H_ */
