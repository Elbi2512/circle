// Bevroren scalar referentie van de oorspronkelijke F9-bitmaprenderer; controleert pixels en clipping.
static void ReferenceFullscreenGraphics(CBcmFrameBuffer &frameBuffer, unsigned nCoreId, const u8 *pLocalVRAM)
{
  (void)nCoreId; // Alle cores gebruiken dezelfde bitmapkleuren.
  if (!pLocalVRAM || !frameBuffer.GetBuffer())
    return;

  constexpr int SRC_W = 256;
  constexpr int SRC_H = 192;

  const u32 fbWidth = frameBuffer.GetWidth();
  const u32 fbHeight = frameBuffer.GetHeight();
  const u32 pitchWords = frameBuffer.GetPitch() / 4;
  u32 *pFB = GetFrameBufferPtr(frameBuffer);

  const int scaleX = 4;
  const int scaleY = 4;
  const int dstW = SRC_W * scaleX;
  const int dstH = SRC_H * scaleY;

  int startX = 0;
  int startY = 0;

  if (g_bTrueFullscreen)
  {
    if (fbWidth > (unsigned)dstW)
      startX = (fbWidth - dstW) / 2;
    if (fbHeight > (unsigned)dstH)
      startY = (fbHeight - dstH) / 2;

    for (unsigned y = 0; y < fbHeight; y++)
    {
      u32 *pRow = pFB + y * pitchWords;
      for (unsigned x = 0; x < fbWidth; x++)
      {
        if (x < (unsigned)startX || x >= (unsigned)(startX + dstW) ||
            y < (unsigned)startY || y >= (unsigned)(startY + dstH))
        {
          pRow[x] = 0xFF000000;
        }
      }
    }
  }

  for (int y = 0; y < SRC_H; y++)
  {
    const u8 *pSrcRow = &pLocalVRAM[y * SRC_W];

    for (int x = 0; x < SRC_W; x++)
    {
      u32 P = CAtomVideo::GetColorARGB(pSrcRow[x]);

      int dstX0 = startX + x * scaleX;
      int dstY0 = startY + y * scaleY;

      for (int dy = 0; dy < scaleY; dy++)
      {
        int py = dstY0 + dy;
        if (py < 0 || py >= (int)fbHeight)
          continue;

        u32 *pDstRow = pFB + py * pitchWords;
        for (int dx = 0; dx < scaleX; dx++)
        {
          int px = dstX0 + dx;
          if (px < 0 || px >= (int)fbWidth)
            continue;
          pDstRow[px] = P;
        }
      }
    }
  }
}
