
#ifndef APP_TIMER_H
#define APP_TIMER_H

//////////////////////////////////////////////////////////////////////////
#define TIMER_NUMS_MAX          2

#define TIMER_TICK_FRQ          100UL

#define TIMER_MS_2_TICKS(ms)    ( ms / (1000UL/TIMER_TICK_FRQ) )

//////////////////////////////////////////////////////////////////////////

/**@brief Timer id type. */
typedef uint8_t app_timer_id_t;

/**@brief Application timeout handler type. */
typedef void (*app_timer_timeout_handler_t)(void);

/**@brief Timer modes. */
typedef enum
{
    APP_TIMER_MODE_SINGLE_SHOT,                 /**< The timer will expire only once. */
    APP_TIMER_MODE_REPEATED                     /**< The timer will restart each time it expires. */
} app_timer_mode_t;

/**@brief Function for initializing the timer module.
 *
 * @note Normally initialization should be done using the APP_TIMER_INIT() macro, as that will both
 *       allocate the buffers needed by the timer module (including aligning the buffers correctly,
 *       and also take care of connecting the timer module to the scheduler (if specified).
 *
 * @retval     NRF_SUCCESS               Successful initialization.
 * @retval     NRF_ERROR_INVALID_PARAM   Invalid parameter (buffer not aligned to a 4 byte
 *                                       boundary or NULL).
 */
uint8_t app_timer_init(void);
void    app_timer_init_start( void );

/**@brief Function for creating a timer instance.
 *
 * @param[out] p_timer_id        Id of the newly created timer.
 * @param[in]  mode              Timer mode.
 * @param[in]  timeout_handler   Function to be executed when the timer expires.
 *
 * @retval     NRF_SUCCESS               Timer was successfully created.
 * @retval     NRF_ERROR_INVALID_PARAM   Invalid parameter.
 * @retval     NRF_ERROR_INVALID_STATE   Application timer module has not been initialized.
 * @retval     NRF_ERROR_NO_MEM          Maximum number of timers has already been reached.
 *
 * @note This function does the timer allocation in the caller's context. It is also not protected
 *       by a critical region. Therefore care must be taken not to call it from several interrupt
 *       levels simultaneously.
 */
uint8_t app_timer_create( app_timer_id_t *            p_timer_id,
                          app_timer_mode_t            mode,
                          app_timer_timeout_handler_t timeout_handler);

/**@brief Function for starting a timer.
 *
 * @param[in]  timer_id        Id of timer to start.
 * @param[in]  timeout_ticks   Number of ticks (of RTC1, including prescaling) to timeout event
 *                             (minimum 5 ticks).
 *
 * @retval     NRF_SUCCESS               Timer was successfully started.
 * @retval     NRF_ERROR_INVALID_PARAM   Invalid parameter.
 * @retval     NRF_ERROR_INVALID_STATE   Application timer module has not been initialized, or timer
 *                                       has not been created.
 * @retval     NRF_ERROR_NO_MEM          Timer operations queue was full.
 *
 * @note The minimum timeout_ticks value is 5.
 * @note For multiple active timers, timeouts occurring in close proximity to each other (in the
 *       range of 1 to 3 ticks) will have a positive jitter of maximum 3 ticks.
 * @note When calling this method on a timer which is already running, the second start operation
 *       will be ignored.
 */
uint8_t app_timer_start(app_timer_id_t timer_id, uint32_t timeout_ticks);

/**@brief Function for stopping the specified timer.
 *
 * @param[in]  timer_id   Id of timer to stop.
 *
 * @retval     NRF_SUCCESS               Timer was successfully stopped.
 * @retval     NRF_ERROR_INVALID_PARAM   Invalid parameter.
 * @retval     NRF_ERROR_INVALID_STATE   Application timer module has not been initialized, or timer
 *                                       has not been created.
 * @retval     NRF_ERROR_NO_MEM          Timer operations queue was full.
 */
uint8_t app_timer_stop(app_timer_id_t timer_id);

/**@brief Function for returning the current value of the RTC1 counter.
 *
 * @param[out] p_ticks   Current value of the RTC1 counter.
 *
 */
void  app_timer_cnt_get(uint32_t * p_ticks);

#endif
