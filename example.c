/**
  ******************************************************************************
  * file           : example.c
  * brief          : example program body
  ******************************************************************************
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* Includes ------------------------------------------------------------------*/
#include "example.h"
#include "m95256.h"
#include <stdio.h>

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
#define LOCK_ID_PAGE_EXECUTE 0U /* Set to 1 to execute the permanent ID page lock sequence */

#define SIZE100         100U   /* Small block size reserved for local tests                 */
#define SIZE200         200U   /* Size used for page-level buffers                          */
#define SIZE1024        1024U  /* Size used for full-array tests (1 KByte)                  */

/* Private variables ---------------------------------------------------------*/
m95256_object_t *pM952560;             /* Pointer to the M95256 driver object instance           */
uint8_t ReceiveBuff[SIZE1024] = {0};   /* General-purpose receive buffer for data and ID reads   */
uint8_t ReadBuff[SIZE200] = {0};       /* Auxiliary buffer kept for page tests                   */
uint8_t TransmitBuff[SIZE1024] = {0};  /* General-purpose transmit buffer for write operations   */
uint8_t SampleData_Test_Page[SIZE200] = {0}; /* Reserved for specific page tests (unused here)  */
/**
  * ########## Step 1 ##########
  * The init of M95256 is triggered by the application code
  */
app_status_t app_init(void)
{
  app_status_t return_status = EXEC_STATUS_ERROR;
  /* Get M95256 object pointer from BSP/driver layer */
  pM952560 = MX_M95256_getobject();
  /* Initialize M95256 device instance 0 */
  if (m95256_drv_init(pM952560, MX_M95256) != 0)
  {
    PRINTF("[ERROR] Step 1: M95256 EEPROM init error\r\n");
    goto _app_init_exit;
  }
  PRINTF("[INFO] Step 1: M95256 EEPROM init completed\r\n");

  /* Initialization completed successfully */
  return_status = EXEC_STATUS_INIT_OK;

_app_init_exit:
  return return_status;
}

/**
  * ########## Step 2 ##########
  * Perform Read and Write operations.
  * The values are displayed on the terminal.
  * output: EXEC_STATUS_OK if OK, EXEC_STATUS_ERROR in case of error
  */
app_status_t app_process(void)
{
  app_status_t return_status = EXEC_STATUS_OK;

  /* Test write-enable / write-disable commands and status register updates */
  app_status_t return_status_ed = M95256_TestWriteEnableDisable();

  /* Test single-byte write and read */
  app_status_t return_status_tb = M95256_TestSingleByte();

  /* Test multi-byte data write/read and erase */
  app_status_t return_status_td = M95256_TestData();

#if (M95256_ID_PAGE_ENABLE == 1)
  /* Test ID page read/write sequence */
  app_status_t return_status_tid = M95256_TestIDPage();

  /* Read and display current ID page lock status */
  app_status_t return_status_tidls = M95256_IDPageLockStatus();

  /* Permanently lock ID page (requires LOCK_ID_PAGE_EXECUTE) */
  app_status_t return_status_tidl = M95256_IDPageLock();
#else
  /* ID page tests disabled at compile time; treat as success */
  app_status_t return_status_tid = EXEC_STATUS_OK;
  app_status_t return_status_tidls = EXEC_STATUS_OK;
  app_status_t return_status_tidl = EXEC_STATUS_OK;
#endif /* (M95256_ID_PAGE_ENABLE == 1) */

  /* Consolidate outcomes of all tests into one status value */
  if ((return_status_ed == EXEC_STATUS_OK)
      && (return_status_tb == EXEC_STATUS_OK)
      && (return_status_td == EXEC_STATUS_OK)
      && (return_status_tid == EXEC_STATUS_OK)
      && (return_status_tidls == EXEC_STATUS_OK)
      && (return_status_tidl == EXEC_STATUS_OK))
  {
    PRINTF("\n\nAll test cases PASSED.\r\n");
    return_status = EXEC_STATUS_OK;
  }
  else
  {
    PRINTF("\n\nTest cases FAILED.\r\n");
    return_status = EXEC_STATUS_ERROR;
  }

  return return_status;
}

/** ########## Step 3 ##########
  * In this example, app_deinit is never called and is provided as a reference only.
  */
app_status_t app_deinit(void)
{
  /* Deinitialize M95256 driver and release associated resources */
  if (m95256_drv_deinit(pM952560) != 0)
  {
    PRINTF("[ERROR] Step 3: EEPROM deinit error\r\n");
    return EXEC_STATUS_ERROR;
  }

  return EXEC_STATUS_OK;
}

/**
  * @brief  Test M95256 write-enable and write-disable flow.
  *         Reads status register, enables write, reads again, disables write and re-reads.
  * @param  None
  * @retval app_status_t
  */
app_status_t M95256_TestWriteEnableDisable(void)
{
  PRINTF("[INFO] Test 1: READ STATUS REGISTER\r\n");
  uint8_t regval = 0xFF; /* Local holder for status register content */

  /* Initial status register read */
  if (m95256_drv_read_status_register(pM952560, &regval) != 0)
  {
    PRINTF("Read Status Register ERROR\r\n");
    return EXEC_STATUS_ERROR;
  }

  PRINTF("[INFO] STATUS REGISTER : 0x%x\r\n", regval);

  /* Enable write operations */
  if (m95256_drv_write_enable(pM952560) != 0)
  {
    PRINTF("Write Enable ERROR\r\n");
    return EXEC_STATUS_ERROR;
  }

  PRINTF("[INFO] WRITE ENABLE\r\n");

  /* Status read after write-enable command */
  if (m95256_drv_read_status_register(pM952560, &regval) != 0)
  {
    PRINTF("Read Status Register ERROR\r\n");
    return EXEC_STATUS_ERROR;
  }
  PRINTF("[INFO] STATUS REGISTER : 0x%x\r\n", regval);

  /* Disable write operations */
  if (m95256_drv_write_disable(pM952560) != 0)
  {
    PRINTF("Read Disable ERROR\r\n");
    return EXEC_STATUS_ERROR;
  }
  PRINTF("[INFO] WRITE DISABLE\r\n");

  /* Final status read after write-disable command */
  if (m95256_drv_read_status_register(pM952560, &regval) != 0)
  {
    PRINTF("Read Status Register ERROR\r\n");
    return EXEC_STATUS_ERROR;
  }
  PRINTF("[INFO] STATUS REGISTER : 0x%x\r\n", regval);

  return EXEC_STATUS_OK;
}

/**
  * @brief  Test single-byte write and read on M95256.
  *         Programs one byte, verifies it and then restores it to 0xFF.
  * @param  None
  * @retval app_status_t
  */
app_status_t M95256_TestSingleByte(void)
{
  app_status_t ret_val = EXEC_STATUS_OK;

  PRINTF("\n\n***************************************************************\r\n");
  PRINTF("                   -- SPI M95256 EEPROM TEST SINGLE BYTE-- \r\n");
  PRINTF("***************************************************************\r\n");

  uint8_t tx = 0x89;                /* Test byte pattern to be programmed                      */
  uint8_t rx = 0xFF;                /* Byte read back from memory                              */
  uint16_t target_addr = 0x00;  /* Target address for single-byte test                     */

  /* Read current data at selected address before programming */
  if (m95256_drv_read_byte(pM952560, &rx, target_addr) == 0)
  {
    PRINTF("Read Memory Data : 0x%x at Address : 0x%x\r\n", rx, target_addr);
  }

  /* Enable write access */
  if (m95256_drv_write_enable(pM952560) != 0)
  {
    PRINTF("Write Enable ERROR\r\n");
    return EXEC_STATUS_ERROR;
  }

  /* Program one byte at the chosen address */
  int32_t w_ret = m95256_drv_write_byte(pM952560, &tx, target_addr);

  /* Read back the programmed byte */
  int32_t r_ret = m95256_drv_read_byte(pM952560, &rx, target_addr);

  if ((w_ret == 0) && (r_ret == 0))
  {
    if (rx == tx)
    {
      PRINTF("TestByte | Target: %s | Address: 0x%u | TX: 0x%x | RX: 0x%x | Result: PASSED \r\n",
             "M95256", target_addr, tx, rx);

      /* Clear the location after test by programming 0xFF */
      if (m95256_drv_write_enable(pM952560) != 0)
      {
        PRINTF("Write Enable ERROR\r\n");
        return EXEC_STATUS_ERROR;
      }
      else
      {
        tx = 0xFF;
        m95256_drv_write_byte(pM952560, &tx, target_addr);
      }
    }
    else
    {
      PRINTF("TestByte | Target: %s| Address: %u | Result: FAILED \r\n", "M95256", target_addr);
      ret_val = EXEC_STATUS_ERROR;
    }
  }
  else
  {
    PRINTF("TestByte | Target: %s| Write or Read Operation FAILED \r\n", "M95256");
    ret_val = EXEC_STATUS_ERROR;
  }

  return ret_val;
}

/**
  * @brief  Test multi-byte data write/read on M95256.
  *         Writes 1024 bytes, verifies them and then erases them to 0xFF.
  * @param  None
  * @retval app_status_t
  */
app_status_t M95256_TestData(void)
{

  app_status_t ret_val = EXEC_STATUS_OK;
  uint16_t idx;

  PRINTF("\n\n***************************************************************\r\n");
  PRINTF("                   -- SPI M95256 EEPROM TEST DATA-- \r\n");
  PRINTF("***************************************************************\r\n");

  uint16_t target_addr = 0x10;       /* Start address used for 1 KByte test                    */
  memset(ReceiveBuff, 0x00, sizeof(ReceiveBuff));

  /* Display memory contents before write */
  PRINTF("\n\nMemory contents before write (1024 bytes): \r\n");
  if (m95256_drv_read_data(pM952560, ReceiveBuff, target_addr, SIZE1024) == 0)
  {
    for (idx = 0; idx < SIZE1024; idx++)
    {
      PRINTF("0x%x ", ReceiveBuff[idx]);
    }
  }

  /* Prepare transmit buffer with fixed pattern 0xAB and write it */
  memset(TransmitBuff, 0xAB, sizeof(TransmitBuff));
  int32_t w_ret = m95256_drv_write_data(pM952560, TransmitBuff, target_addr, SIZE1024);

  /* Clear receive buffer and read back the programmed data */
  memset(ReceiveBuff, 0x00, sizeof(ReceiveBuff));
  int32_t r_ret = m95256_drv_read_data(pM952560, ReceiveBuff, target_addr, SIZE1024);

  if ((w_ret == 0) && (r_ret == 0))
  {
    PRINTF("\n\nMemory contents after write: \r\n");
    /* Compare each byte and print while data matches */
    for (idx = 0; idx < SIZE1024; idx++)
    {
      if (TransmitBuff[idx] == ReceiveBuff[idx])
      {
        PRINTF("0x%x ", ReceiveBuff[idx]);
      }
      else
      {
        break;
      }
    }

    if (idx == SIZE1024)
    {
      PRINTF("\nAll data to M95256 written successfully!\r\n");
    }
    else
    {
      PRINTF("Error in M95256 write.\r\n");
      return EXEC_STATUS_ERROR;
    }

    /* Clear tested memory area back to 0xFF */
    PRINTF("\nReset memory to 0xFF from Address:0x%2.2X \r\n", target_addr);
    memset(TransmitBuff, 0xFF, sizeof(TransmitBuff));

    if (m95256_drv_write_data(pM952560, TransmitBuff, target_addr, SIZE1024) != 0)
    {
      ret_val = EXEC_STATUS_ERROR;
    }
    else
    {
      /* Read back after erase to confirm contents */
      memset(ReceiveBuff, 0x00, sizeof(ReceiveBuff));
      if (m95256_drv_read_data(pM952560, ReceiveBuff, target_addr, SIZE1024) == 0)
      {
        for (idx = 0; idx < SIZE1024; idx++)
        {
          PRINTF("0x%x ", ReceiveBuff[idx]);
        }
      }
      PRINTF("\nMemory contents of M95256 cleared to 0xFF \r\n");
    }

  }
  else
  {
    PRINTF("M95256 Test Memory Data: FAILED \r\n");
    ret_val = EXEC_STATUS_ERROR;
  }

  return ret_val;
}

#if (M95256_ID_PAGE_ENABLE == 1)
/**
  * @brief  Test ID page read/write on M95256.
  *         Reads ID page, writes pattern, verifies it and restores to 0xFF.
  * @param  None
  * @retval app_status_t
  */
app_status_t  M95256_TestIDPage(void)
{
  app_status_t ret_val = EXEC_STATUS_OK;
  uint16_t idx;

  PRINTF("\n\n***************************************************************\r\n");
  PRINTF("                   -- SPI M95256 EEPROM TEST ID PAGE -- \r\n");
  PRINTF("***************************************************************\r\n");

  uint16_t target_addr = 0x00;       /* Base address of ID page                                */
  memset(ReceiveBuff, 0x00, sizeof(ReceiveBuff));

  /* Dump ID page contents before modification */
  PRINTF("\n\nMemory contents of ID Page before write (64 bytes): \r\n");
  if (m95256_drv_read_id_page(pM952560, ReceiveBuff, target_addr, M95256_PAGESIZE) == 0)
  {
    for (idx = 0; idx < M95256_PAGESIZE; idx++)
    {
      PRINTF("0x%x ", ReceiveBuff[idx]);
    }
  }

  /* Prepare transmit pattern for ID page (0x55) */
  memset(TransmitBuff, 0x55, sizeof(TransmitBuff));

  /* Enable write for ID page programming */
  if (m95256_drv_write_enable(pM952560) != 0)
  {
    PRINTF("Write Enable ERROR\r\n");
    return EXEC_STATUS_ERROR;
  }

  /* Program ID page with pattern */
  int32_t w_ret = m95256_drv_write_id_page(pM952560, TransmitBuff, target_addr, M95256_PAGESIZE);

  /* Read back ID page contents */
  memset(ReceiveBuff, 0x00, sizeof(ReceiveBuff));
  int32_t r_ret = m95256_drv_read_id_page(pM952560, ReceiveBuff, target_addr, M95256_PAGESIZE);

  if ((w_ret == 0) && (r_ret == 0))
  {
    PRINTF("\n\nMemory contents after write: \r\n");
    /* Compare each byte and print up to the first mismatch */
    for (idx = 0; idx < SIZE1024; idx++)
    {
      if (TransmitBuff[idx] == ReceiveBuff[idx])
      {
        PRINTF("0x%x ", ReceiveBuff[idx]);
      }
      else
      {
        break;
      }
    }

    if (idx == M95256_PAGESIZE)
    {
      PRINTF("\nAll data to M95256 ID Page written successfully!\r\n");
    }
    else
    {
      PRINTF("\r\nError in M95256 write.\r\n");
      return EXEC_STATUS_ERROR;
    }

    /* Clear ID page contents back to 0xFF */
    PRINTF("\nReset ID Page memory to 0xFF from Address:0x%2.2X \r\n", target_addr);
    memset(TransmitBuff, 0xFF, sizeof(TransmitBuff));

    /* Enable write before erasing ID page */
    if (m95256_drv_write_enable(pM952560) != 0)
    {
      PRINTF("Write Enable ERROR\r\n");
      return EXEC_STATUS_ERROR;
    }

    if (m95256_drv_write_id_page(pM952560, TransmitBuff, target_addr, M95256_PAGESIZE) != 0)
    {
      ret_val = EXEC_STATUS_ERROR;
    }
    else
    {
      /* Read back ID page to confirm erase */
      memset(ReceiveBuff, 0x00, sizeof(ReceiveBuff));
      if (m95256_drv_read_id_page(pM952560, ReceiveBuff, target_addr, M95256_PAGESIZE) == 0)
      {
        for (idx = 0; idx < M95256_PAGESIZE; idx++)
        {
          PRINTF("0x%x ", ReceiveBuff[idx]);
        }
      }
      PRINTF("\nID Page Memory contents of M95256 cleared to 0xFF \r\n");
    }

  }
  else
  {
    PRINTF("M95256 Test ID Page Memory Data: FAILED \r\n");
    ret_val = EXEC_STATUS_ERROR;
  }

  return ret_val;
}

/**
  * @brief  Read and display ID page lock status on M95256.
  * @param  None
  * @retval app_status_t
  */
app_status_t M95256_IDPageLockStatus(void)
{
  uint8_t lock_status;            /* Holds returned ID page lock status bit                   */
  app_status_t ret_val = EXEC_STATUS_OK;

  PRINTF("\n\n***************************************************************\r\n");
  PRINTF("             -- SPI M95256 EEPROM ID PAGE LOCK STATUS -- \r\n");
  PRINTF("***************************************************************\r\n");

  if (m95256_drv_read_id_page_lock_status(pM952560, &lock_status) != 0)
  {
    ret_val = EXEC_STATUS_ERROR;
  }
  else
  {
    if (lock_status == 0U)
    {
      PRINTF("\n\rID Page Lock not active\r\n");
    }
    else
    {
      PRINTF("\n\rID Page Lock active\r\n");
    }

  }

  return ret_val;
}

/**
  * @brief  Permanently lock ID page on M95256 when enabled by compile-time switch.
  * @param  None
  * @retval app_status_t
  */
app_status_t M95256_IDPageLock(void)
{

  app_status_t ret_val = EXEC_STATUS_UNKNOWN;

  PRINTF("\n\n***************************************************************\r\n");
  PRINTF("             -- SPI M95256 EEPROM LOCK ID PAGE PERMANENTLY -- \r\n");
  PRINTF("***************************************************************\r\n");

#if (!LOCK_ID_PAGE_EXECUTE)
  /* ID page lock sequence is disabled; only a warning is printed */
  PRINTF("[WARN] Enable Lock ID Page function in Application to execute! \r\n");
  ret_val = EXEC_STATUS_OK;
#else
  /* Request permanent ID page lock from driver */
  if (m95256_drv_lock_id_page(pM952560) != 0)
  {
    ret_val = EXEC_STATUS_ERROR;
  }
  else
  {
    ret_val = EXEC_STATUS_OK;
  }
#endif /* LOCK_ID_PAGE_EXECUTE */

  return ret_val;
}

#endif /* (M95256_ID_PAGE_ENABLE == 1) */
