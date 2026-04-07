/** @file request_types.h
 */
#ifndef REQUEST_TYPES_H
#define REQUEST_TYPES_H

/******************************************************************************
 * Includes
 *****************************************************************************/
#include <stdint.h>
#include <stdbool.h>

/** @brief The maximum number of times to attempt a request. */
#define MAX_RE_ATTEMPTS         3
/** @brief The maximum number of payloads in a message. */
#define MAX_PAYLOADS            10   
/** @brief The maximum length of data in a message. */
#define MAX_DATA_LEN            16      
/** @brief The maximum length of a payload in a message. */
#define MAX_PAYLOAD_LEN         64    
/** @brief The maximum length of data in a payload. */
#define MAX_PAYLOAD_DATA        5

/** @brief The maximum length of a URL string. */
#define URL_STR_LEN             200     
/** @brief The maximum length of an image string. */
#define IMAGE_STR_LEN           20      
/** @brief The maximum length of an intent string. */
#define INTENT_STR_LEN          40
/** @brief The maximum length of an action string. */
#define ACTION_STR_LEN          30
/** @brief The maximum length of a payload string. */
#define PAYLOAD_STR_LEN         30
/** @brief The maximum length of a user ID string. */
#define USER_ID_STR_LEN         40      
/** @brief The maximum length of a product string. */
#define PRODUCT_STR_LEN         30    
/** @brief The maximum length of a MAC address string. */
#define MAC_ADDRESS_LEN         17    
/** @brief The maximum length of a model number string. */
#define MODEL_NO_STR_LEN        20      
/** @brief The maximum length of a protocol string. */
#define PROTOCOL_STR_LEN        20    
/** @brief The maximum number of a request ID string. */
#define REQUREST_ID_STR_LEN     40 
/** @brief The maximum number of a manufacturer string. */
#define MANUFACTURER_STR_LEN    30  

/**
 *  @struct address_t
 *  @brief Structure representing a MAC address and endpoint number.
 *  
 *  This structure is used to represent a MAC address and endpoint number for network communication.
 *  The MAC address is stored as a character array of length MAC_ADDRESS_LEN, and the endpoint number is an 8-bit unsigned integer.
 */
typedef struct
{
		char mac[MAC_ADDRESS_LEN]; /**< The MAC address represented as a character array. */
		uint8_t endpoint; /**< The endpoint number. */
} address_t;

/**
 *  @struct state_t
 *  @brief Struct representing a state in the payload of an action in a request.
 */
typedef struct
{
		double data; /**< A variable of type double representing data/value of the payload. */
		uint8_t stateType; /**< A variable of type uint8_t representing the type of a state. */
		char name[PAYLOAD_STR_LEN]; /**<  A character array variable of length PAYLOAD_STR_LEN representing the name of a state. */
} state_t;

/**
 *  @struct payload_data_t
 *  @brief Struct representing the payload data name and value.
 */
typedef struct
{
		uint64_t value; /*!< Payload Value. */
		char name[PAYLOAD_STR_LEN]; /*!< Payload Name. */
} payload_data_t;

/**
 *  @struct payload_t
 *  @brief Struct representing the payload data and number of Data.
 */
typedef struct
{
		uint8_t numData; /*!< Payload Number of Data. */
		payload_data_t data[MAX_PAYLOAD_DATA]; /*!< Payload Data Structure. see payload_data_t */
} payload_t;

/** @struct action_t
 *  @brief A structure representing the informations of the actions.
 */
typedef struct
{
		uint16_t status; /**< A variable of type long integer representing the status of the action. */
		uint8_t numPayloads; /**< A variable of type integer representing the number of payloads in the action. */
		char name[ACTION_STR_LEN]; /**< A variable of type character array representing the name of the action. */
		payload_t payload[MAX_PAYLOADS]; /**< A structure representing the name of the payload. see payload_t */
} action_t;

/** @struct body_t
 *  @brief A structure representing the body of the message received.
 */
typedef struct
{
		uint8_t numActions; /**< A variable of type integer representing the number of Actions in the body. */
		uint8_t numResponses; /**< A variable of type integer representing the number of Responses in the body. */
		action_t action[5]; /**< A structure representing the name of the action.see action_t */
} body_t;

/** @struct url_t
 *  @brief A structure representing the information of the URL received.
 */
typedef struct
{
		address_t address; /**< A structure representing the address in the URL.see address_t */
		char protocol[PROTOCOL_STR_LEN]; /**< A variable of type character array representing the protocol name. */
		char product[PRODUCT_STR_LEN]; /**< A variable of type character array representing the product name. */
		char manufacturer[MANUFACTURER_STR_LEN]; /**< A variable of type character array representing the manufacturer name. */
} url_t;

/** @struct headers_t
 *  @brief A structure representing the information of the header received in the request.
 */
typedef struct
{
		uint8_t timeOut; /**< A variable of type integer representing the timeout of the header. */
		char intent[INTENT_STR_LEN]; /**< A variable of type character array representing the intent of the header. */
		char userId[USER_ID_STR_LEN]; /**< A variable of type character array representing the userID of the header. */
		char requestId[REQUREST_ID_STR_LEN]; /**< A variable of type character array representing the requestID of the header. */
} headers_t;

/** @struct request_t
 *  @brief A structure representing the information of the request received from cloud.
 */
typedef struct
{
		uint16_t status; /**< A variable of type integer representing the status of the request. */
		headers_t headers; /**< A structure representing the headers in the request.see headers_t */
		url_t url; /**< A structure representing the url in the request.see url_t */
		body_t body; /**< A structure representing the body of the request.see body_t */
} request_t;

/** @struct delete_t
 *  @brief A structure representing the information to delete a smart device.
 */
typedef struct
{
		uint16_t status; /**< A variable of type integer representing the status of the request. */
		headers_t headers; /**< A structure representing the headers in the request.see headers_t */
		char model[MODEL_NO_STR_LEN]; /**< A variable of type character array representing the model number. */
		char product[PRODUCT_STR_LEN]; /**< A variable of type character array representing the product name. */
		char manufacturer[MANUFACTURER_STR_LEN]; /**< A variable of type character array representing the manufacturer name. */
		address_t address; /**< A structure representing the address of the smart device.see address_t */
} delete_t;

/** @struct remove_t
 *  @brief A structure representing the information to remove a supported device type in the smart device.
 */
typedef struct
{
		uint16_t status; /**< A variable of type integer representing the status of the request. */
		headers_t headers; /**< A structure representing the headers in the request.see headers_t */
		url_t url; /**< A structure representing the url in the request.see url_t */
} remove_t;

/** @struct capability_t
 *  @brief A structure representing the information of the supported smart device capability.
 */
typedef struct
{
		char capabilityName[PAYLOAD_STR_LEN]; /**< A variable of type character array representing the capability name. */
} capability_t;

/** @struct replace_t
 *  @brief A structure representing the information to replace a supported device type in the smart device.
 */
typedef struct
{
		uint16_t status; /**< A variable of type integer representing the status of the request. */
		headers_t headers; /**< A structure representing the headers in the request.see headers_t */
		url_t url; /**< A structure representing the url in the request.see url_t */
		uint8_t numCapabilities; /**< A variable of type integer representing the number of capabilities. */
		capability_t capability[MAX_PAYLOAD_DATA]; /**< A structure representing the capability in the request.see capability_t */
		char supportedDeviceTypeName[PAYLOAD_STR_LEN]; /**< A variable of type character array representing the supported device type name. */
		char supportedDeviceLoadType[PAYLOAD_STR_LEN]; /*!< A variable of type character array representing the supported device load type */
} replace_t;

/** @struct report_t
 *  @brief A structure representing the information of supported device report action.
 */
typedef struct
{
		char intent[INTENT_STR_LEN]; /**< A variable of type character array representing the intent of the header. */
		uint8_t endpiont; /**< A variable of type integer representing the endpoint id. */
		uint8_t numStates; /**< A variable of type integer representing the number of states that are to be reported. */
		state_t state[MAX_PAYLOADS]; /**< A structure representing the endpoint state to be reported.see state_t */
} report_t;

#endif /* REQUEST_TYPES_H */
