/** \file status_code.h
 * This file contains all the error code/ status code of any successful or unsuccessful request.
 */
#ifndef STATUS_CODE_H
#define STATUS_CODE_H

/** @brief Maximum length of the message string. */
#define MSG_STR_LEN						      100             
/** @brief Maximum length of the information message string. */
#define INFORMATION_MSG_LEN	            100         
/** @brief Maximum length of the successful message string. */
#define SUCCESSFULL_MSG_LEN               200             
/** @brief Maximum length of the redirection message string. */
#define REDIRECTION_MSG_LEN	            300   
/** @brief Maximum length of the client message string. */
#define CLIENT_MSG_LEN                    400         
/** @brief Maximum length of the server message string. */
#define SERVER_MSG_LEN				         500             
/** @brief Maximum length of the unknown message string. */
#define UNKNOWN_MSG_LEN				         600             

/** @brief The status code for "Continue". */
#define CONTINUE_					            100 
/** @brief The status code for "Switching Protocols". */
#define SWITCHING_PROTOCOLS			      101 
/** @brief The status code for "Processing". */
#define PROCESSING					         102    

/** @brief The status code for "OK - Everything is normal". */
#define OK_EVERYTHING_IS_NORMAL	         200        
/** @brief The status code for "Created". */
#define CREATED	                        201             
/** @brief The status code for "Accepted". */
#define ACCEPTED					            202             
/** @brief The status code for "Non-Authoritative Information". */
#define NON_AUTHORITATIVE_INFORMATION     203             
/** @brief The status code for "No Content". */
#define NO_CONTENT					         204            
/** @brief The status code for "Reset Content". */
#define RESET_CONTENT				         205           
/** @brief The status code for "Partial Content". */
#define PARTIAL_CONTENT				         206            
/** @brief The status code for "Multi-Status". */
#define MULTI_STATUS				            207             
/** @brief The status code for "Already Reported". */
#define ALREADY_REPORTED			         208             
/** @brief The status code for "IM Used". */
#define IM_USED						         209             

/** @brief The status code for "Multiple Choices". */
#define MULTIPLE_CHOICES                300       
/** @brief The status code for "Moved Permanently". */
#define MOVED_PERMANENTLY               301         
/** @brief The status code for "Found". */
#define FOUND                           302        
/** @brief The status code for "See Other". */
#define SEE_OTHER                       303        
/** @brief The status code for "Not Modified". */
#define NOT_MODIFIED                    304         
/** @brief An unused status code (Reserved for future use). */
#define UNUSED                          306         
/** @brief The status code for "Temporary Redirect". */
#define TEMPORARY_REDIRECT              307         

/** @brief The status code for "Bad Request". */
#define BAD_REQUEST                                               400         
/** @brief The status code for "Must be Authenticated". */
#define MUST_BE_AUTHENTICATED                                     401         
/** @brief The status code for "Payment Required (Not Used Really)". */
#define PAYMENT_REQUIRED_NOT_USED_REALLY                          402        
/** @brief The status code for "Forbidden - Server Refuses to Give You a File". */
#define FORBIDDEN_SERVER_REFUSES_TO_GIVE_YOU_A_FILE               403        
/** @brief The status code for "Not Found". */
#define NOT_FOUND                                                 404         
/** @brief The status code for "Method Not Allowed". */
#define METHOD_NOT_ALLOWED                                        405         
/** @brief The status code for "Not Acceptable". */
#define NOT_ACCEPTABLE                                            406        
/** @brief The status code for "Proxy Authentication Required". */
#define PROXY_AUTHENTICATION_REQUIRED                             407         
/** @brief The status code for "Request Timeout - Browser Took Too Long to Request". */
#define REQUEST_TIMEOUT_BROWSER_TOOK_TOO_LONG_TO_REQUEST          408     

/** @brief The status code for "Conflict". */
#define CONFLICT                        409    
/** @brief The status code for "Gone". */
#define GONE                            410       
/** @brief The status code for "Length Required". */
#define LENGTH_REQUIRED                 411      
/** @brief The status code for "Precondition Failed". */
#define PRECONDITION_FAILED             412         
/** @brief The status code for "Request Entity Too Large". */
#define REQEUST_ENTITY_TOO_LARGE        413        
/** @brief The status code for "Request-URL Too Large". */
#define REQEUST_URL_TOO_LARGE           414         
/** @brief The status code for "Unsupported Media Type". */
#define UNSUPPORTED_MEDIA_TYPE          415        
/** @brief The status code for "Requested Range Not Satisfiable". */
#define REQUEST_RANGE_NOT_SATISFIABLE   416         
/** @brief The status code for "Expectation Failed". */
#define EXPECTATION_FAILED              417        
/** @brief The status code for "Unprocessable Entity". */
#define UNPROCESSABLE_ENTITY            422         
/** @brief The status code for "Locked". */
#define LOCKED                          423        
/** @brief The status code for "Failed Dependency". */
#define FAILED_DEPENDENCY               424         
/** @brief The status code for "Unordered Collection". */
#define UNORDERED_COLLECTION            425         
/** @brief The status code for "Upgrade Required". */
#define UPGRADE_REQUIRED                426         

/** @brief The status code for "Internal Server Error". */
#define INTERNAL_SERVER_ERROR                                        500       
/** @brief The status code for "Not Implemented". */
#define NOT_IMPLEMENTED                                              501        
/** @brief The status code for "Bad Gateway". */
#define BAD_GATEWAY                                                  502       
/** @brief The status code for "Service Unavailable - Too Busy to Respond to a Client". */
#define SERVICE_UNAVAILABLE_TOO_BUSY_TO_RESPOND_TO_A_CLIENT          503 
/** @brief The status code for "Gateway Timeout". */
#define GATEWAY_TIMEOUT                                              504   
/** @brief The status code for "HTTP Version Not Supported". */
#define HTTP_VERSION_NOT_SUPPORTED                                   505     
/** @brief The status code for "Variant Also Negotiates". */
#define VARIANT_ALSO_NEGOTIATES                                      506      
/** @brief The status code for "Insufficient Storage". */
#define INSUFFICIENT_STORAGE                                         507         
/** @brief The status code for "Not Extended". */
#define NOT_EXTENDED                                                 508        
/** @brief The status code for "Network Authentication Required". */
#define NETWORK_AUTHENTICATION_REQUIRED                              511         

/** @fn void status_code_get_response_message(uint16_t status_code, const char * key, char *message)
 *  @brief Generates a response message for a given HTTP status code.
 *  @details  function takes a HTTP status code and a key string as input and generates an appropriate response message for the status code.
 *  The generated message is assigned to the message pointer provided as input.
 * 
 *  @param status_code The HTTP status code for which the response message is to be generated.
 *  @param key The key string associated with the status code.
 *  @param message A pointer to a character array where the generated response message is to be stored.
 * 
 *  @remark Function does not return anything.
 */
void status_code_get_response_message(uint16_t status_code, const char *key, char *message);

#endif /* STATUS_CODE_H */
