#include "ca_com.h"

void Communication_Call_Back(uint8_t *Buffer, uint16_t Length)
{
    (void)Buffer;
    (void)Length;

    HAL_GPIO_WritePin(GPIOH, GPIO_PIN_12 | GPIO_PIN_11 | GPIO_PIN_10, GPIO_PIN_RESET);
    uint8_t temp_data[] = "00000000";
    UART_Send_Data(&huart1, temp_data, 8);
    UART_Send_Data(&huart6, temp_data, 8);
}

static uint8_t remote_data_is_valid(const RC_ctrl_t *rc_data)
{
    return !(rc_data->rc.ch[1] == 0 && rc_data->rc.ch[2] == 0 &&
             rc_data->rc.ch[3] == 0 && rc_data->rc.ch[4] == 0 &&
             rc_data->rc.ch[5] == 0 && rc_data->rc.ch[6] == 0 &&
             rc_data->rc.ch[7] == 0 && rc_data->rc.ch[8] == 0 &&
             rc_data->rc.ch[9] == 0);
}

static void clear_command(uint8_t *buffer)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        buffer[i] = '0';
    }

    // A board Parse_Motion uses cmd[1] == '2' for forward/back/left/right.
    buffer[1] = '2';
}

/**
 * @brief Send remote-control command to A1.
 *
 * A board drv_communication.cpp Parse_Motion command format:
 * buffer[0]: 0 brake, 1 move
 * buffer[1]: 0 left rotate, 1 right rotate, 2 linear/strafe
 * buffer[2]: 0 forward, 1 back, 2 left strafe, 3 right strafe
 * buffer[3]: DM motor command, 0 stop, 1 run
 * buffer[4]: speed mode, 0 low, 1 high
 * buffer[5]: Benmo motor command, 0 stop, 1 run
 * buffer[6]: reserved by A1, RobStride is controlled by send_data_to_a2()
 * buffer[7]: reserved
 */
void send_data_to_a1(UART_HandleTypeDef *huart, uint8_t *buffer)
{
    clear_command(buffer);

    const RC_ctrl_t *rc_data = get_remote_control_point();
    if (!remote_data_is_valid(rc_data))
    {
        return;
    }

    if (rc_data->rc.ch[8] <= 400)
    {
        buffer[4] = '0';
    }
    else if (rc_data->rc.ch[8] >= 1200)
    {
        buffer[4] = '1';
    }
    else
    {
        return;
    }

    if (rc_data->rc.ch[4] >= 1600)
    {
        buffer[3] = '1';
    }

    if (rc_data->rc.ch[5] >= 1200)
    {
        buffer[5] = '1';
    }

    if (rc_data->rc.ch[0] >= 1600)
    {
        buffer[0] = '1';
        buffer[1] = '0';
    }
    else if (rc_data->rc.ch[0] <= 360)
    {
        buffer[0] = '1';
        buffer[1] = '1';
    }
    else if (rc_data->rc.ch[2] <= 400)
    {
        buffer[0] = '1';
        buffer[1] = '2';
        buffer[2] = '0';
    }
    else if (rc_data->rc.ch[2] >= 1200)
    {
        buffer[0] = '1';
        buffer[1] = '2';
        buffer[2] = '1';
    }
    else if (rc_data->rc.ch[3] >= 1600)
    {
        buffer[0] = '1';
        buffer[1] = '2';
        buffer[2] = '2';
    }
    else if (rc_data->rc.ch[3] <= 360)
    {
        buffer[0] = '1';
        buffer[1] = '2';
        buffer[2] = '3';
    }

    UART_Send_Data(huart, buffer, 8);

    if (buffer[0] == '0')
    {
        HAL_GPIO_WritePin(GPIOH, GPIO_PIN_12 | GPIO_PIN_11 | GPIO_PIN_10, GPIO_PIN_RESET);
    }
    else
    {
        HAL_GPIO_WritePin(GPIOH, GPIO_PIN_12 | GPIO_PIN_11 | GPIO_PIN_10, GPIO_PIN_SET);
    }
}

/**
 * @brief Send remote-control command to A2.
 *
 * A2 controls RobStride wheels:
 * buffer[6]: front wheels, 0 hold, 1 run
 * buffer[7]: rear wheels, 0 hold, 1 run
 */
void send_data_to_a2(UART_HandleTypeDef *huart, uint8_t *buffer)
{
    clear_command(buffer);

    const RC_ctrl_t *rc_data = get_remote_control_point();
    if (!remote_data_is_valid(rc_data))
    {
        return;
    }

    if (rc_data->rc.ch[7] >= 1200)
    {
        buffer[6] = '1';
    }

    if (rc_data->rc.ch[6] >= 1200)
    {
        buffer[7] = '1';
    }

    UART_Send_Data(huart, buffer, 8);
    if (buffer[6] == '1' || buffer[7] == '1')
    {
        HAL_GPIO_WritePin(GPIOH, GPIO_PIN_12 | GPIO_PIN_11 | GPIO_PIN_10, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(GPIOH, GPIO_PIN_12 | GPIO_PIN_11 | GPIO_PIN_10, GPIO_PIN_RESET);
    }
}
