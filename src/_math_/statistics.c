/*****************************************************************************/
/*                                                  ###                      */
/*       #####          ###    ###                  ###  CREATE: 2019-01-21  */
/*     #######          ###    ###      [MATH]      ###  ~~~~~~~~~~~~~~~~~~  */
/*    ########          ###    ###                  ###  MODIFY: XXXX-XX-XX  */
/*    ####  ##          ###    ###                  ###  ~~~~~~~~~~~~~~~~~~  */
/*   ###       ### ###  ###    ###    ####    ####  ###   ##  +-----------+  */
/*  ####       ######## ##########  #######  ###### ###  ###  |  A NEW C  |  */
/*  ###        ######## ########## ########  ###### ### ###   | FRAMEWORK |  */
/*  ###     ## #### ### ########## ###  ### ###     ######    |  FOR ALL  |  */
/*  ####   ### ###  ### ###    ### ###  ### ###     ######    | PLATFORMS |  */
/*  ########## ###      ###    ### ######## ####### #######   |  AND ALL  |  */
/*   #######   ###      ###    ### ########  ###### ###  ###  | COMPILERS |  */
/*    #####    ###      ###    ###  #### ##   ####  ###   ##  +-----------+  */
/*  =======================================================================  */
/*  >>>>>>>>>>>>>>>>>>>>>> CrHack 统计相关计算函数库 <<<<<<<<<<<<<<<<<<<<<<  */
/*  =======================================================================  */
/*****************************************************************************/

#include "memlib.h"
#include "msclib.h"
#include "phylib.h"

#ifndef _CR_NO_STDC_
    #include <math.h>
#endif

/*
=======================================
    均值/方差/标准差计算
=======================================
*/
CR_API fpxx_t
statistics (
  __CR_IN__ const fpxx_t*   data,
  __CR_IN__ uint_t          count,
  __CR_OT__ fpxx_t*         sd2,
  __CR_OT__ fpxx_t*         sd
    )
{
    uint_t  idx;
    fpxx_t  acc, tmp;
    fpxx_t  num, avg = 0;

    /* 平均值 */
    num = (fpxx_t)count;
    for (idx = 0; idx < count; idx++)
        avg += data[idx];
    avg /= num;

    if (sd2 != NULL || sd != NULL)
    {
        /* 方差 */
        for (acc = 0, idx = 0; idx < count; idx++) {
            tmp = data[idx] - avg;
            acc += tmp * tmp;
        }
        acc /= num;
        if (sd2 != NULL)
            *sd2 = acc;

        /* 标准差 */
        if (sd != NULL)
            *sd = XSQRT(acc);
    }
    return (avg);
}

/*
=======================================
    协方差/相关系数计算
=======================================
*/
CR_API fpxx_t
covariance (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          count,
  __CR_OT__ fpxx_t*         pxy
    )
{
    uint_t  idx;
    fpxx_t  num, exy = 0;
    fpxx_t  ex, ey, sdx, sdy;

    /* 计算均值和方差 */
    if (pxy != NULL) {
        ex = statistics(x, count, &sdx, NULL);
        ey = statistics(y, count, &sdy, NULL);
    }
    else {
        ex = statistics(x, count, NULL, NULL);
        ey = statistics(y, count, NULL, NULL);
        sdx = sdy = 1;
    }

    /* 计算协方差 */
    num = (fpxx_t)count;
    for (idx = 0; idx < count; idx++)
        exy += (x[idx] - ex) * (y[idx] - ey);
    exy /= num;

    /* 计算相关系数 */
    if (pxy != NULL) {
        if (sdx <= 0 || sdy <= 0)
            *pxy = 0;
        else
            *pxy = exy / XSQRT(sdx * sdy);
    }
    return (exy);
}

/*
=======================================
    皮尔逊相似度
=======================================
*/
CR_API fpxx_t
sim_pearson (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          num
    )
{
    fpxx_t  pxy;

    covariance(x, y, num, &pxy);
    return (pxy);
}

/*
=======================================
    欧几里得相似度
=======================================
*/
CR_API fpxx_t
sim_euclidean (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          num
    )
{
    uint_t  idx;
    fpxx_t  delta, dlt2 = 0;
    fpxx_t  sx2 = 0, sy2 = 0;

    for (idx = 0; idx < num; idx++) {
        sx2 += x[idx] * x[idx];
        sy2 += y[idx] * y[idx];
        delta = x[idx] - y[idx];
        dlt2 += delta * delta;
    }
    if (sx2 <= 0 && sy2 <= 0)
        return (1);
    return (1 - XSQRT(dlt2) / (XSQRT(sx2) + XSQRT(sy2)));
}

/*
=======================================
    余弦相似度
=======================================
*/
CR_API fpxx_t
sim_cosine (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          num
    )
{
    uint_t  idx;
    fpxx_t  mul = 0, dv1 = 0, dv2 = 0;

    for (idx = 0; idx < num; idx++) {
        mul += x[idx] * y[idx];
        dv1 += x[idx] * x[idx];
        dv2 += y[idx] * y[idx];
    }
    if (dv1 <= 0 && dv2 <= 0)
        return (1);
    dv1 = XSQRT(dv1 * dv2);
    return ((dv1 <= 0) ? 0 : mul / dv1);
}

/*
=======================================
    杰卡德相似度
=======================================
*/
CR_API fpxx_t
sim_jaccard (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ uint_t          nx,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          ny,
  __CR_IN__ fpxx_t          dlt
    )
{
    uint_t  ii, jj, uu;

    /* 参数过滤 */
    if (ny == 0)
        return ((nx == 0) ? 1 : 0);
    uu = 0;

    /* 传入的必须为集合
       即数组内的元素不能重复 */
    for (ii = 0; ii < nx; ii++)
    for (jj = 0; jj < ny; jj++) {
        if (XABS(x[ii] - y[jj]) <= dlt) {
            uu++;
            break;
        }
    }
    return ((fpxx_t)uu / (fpxx_t)(nx + ny - uu));
}

/*
=======================================
    曼哈顿距离
=======================================
*/
CR_API fpxx_t
distance_manhattan (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          count
    )
{
    uint_t  idx;
    fpxx_t  dlt, sum = 0;

    for (idx = 0; idx < count; idx++) {
        dlt = x[idx] - y[idx];
        sum += XABS(dlt);
    }
    return (sum);
}

/*
=======================================
    欧几里得距离
=======================================
*/
CR_API fpxx_t
distance_euclidean (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          count
    )
{
    uint_t  idx;
    fpxx_t  dlt, sum = 0;

    for (idx = 0; idx < count; idx++) {
        dlt = x[idx] - y[idx];
        sum += dlt * dlt;
    }
    return (XSQRT(sum));
}

/*
=======================================
    切比雪夫距离
=======================================
*/
CR_API fpxx_t
distance_chebyshev (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          count
    )
{
    uint_t  idx;
    fpxx_t  dlt, big = 0;

    for (idx = 0; idx < count; idx++) {
        dlt = XABS(x[idx] - y[idx]);
        if (big < dlt) big = dlt;
    }
    return (big);
}

/*
=======================================
    闵可夫斯基距离
=======================================
*/
CR_API fpxx_t
distance_minkowski (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          count,
  __CR_IN__ fpxx_t          p
    )
{
    uint_t  idx;
    fpxx_t  dlt, sum = 0;

    if (p < 1)
        return (CR_PHY_INV);
    for (idx = 0; idx < count; idx++) {
        dlt = XABS(x[idx] - y[idx]);
        sum += XPOW(dlt, p);
    }
    return (XPOW(sum, 1 / p));
}

/*
=======================================
    余弦距离
=======================================
*/
CR_API fpxx_t
distance_cosine (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          count
    )
{
    return (1 - sim_cosine(x, y, count));
}

/*
=======================================
    汉明距离 (字符)
=======================================
*/
CR_API uint_t
distance_hamming_cha (
  __CR_IN__ const ansi_t*   x,
  __CR_IN__ const ansi_t*   y,
  __CR_IN__ uint_t          count
    )
{
    uint_t  idx, chg = 0;

    for (idx = 0; idx < count; idx++) {
        if (x[idx] != y[idx])
            chg++;
    }
    return (chg);
}

/*
=======================================
    汉明距离 (二进制位)
=======================================
*/
CR_API uint_t
distance_hamming_bit (
  __CR_IN__ const byte_t*   x,
  __CR_IN__ const byte_t*   y,
  __CR_IN__ uint_t          count
    )
{
    uint_t  idx, nn = 0;

    for (idx = 0; idx < count; idx++)
        nn += count_bits08(x[idx] ^ y[idx]);
    return (nn);
}

/*
=======================================
    汉明重量差 (二进制位, 非度量)
=======================================
*/
CR_API uint_t
distance_popcount (
  __CR_IN__ const byte_t*   x,
  __CR_IN__ const byte_t*   y,
  __CR_IN__ uint_t          count
    )
{
    uint_t  idx, aa = 0, bb = 0;

    for (idx = 0; idx < count; idx++) {
        aa += count_bits08(x[idx]);
        bb += count_bits08(y[idx]);
    }
    return (aa >= bb ? aa - bb : bb - aa);
}

/*
=======================================
    杰卡德距离
=======================================
*/
CR_API fpxx_t
distance_jaccard (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ uint_t          nx,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          ny,
  __CR_IN__ fpxx_t          dlt
    )
{
    return (1 - sim_jaccard(x, nx, y, ny, dlt));
}

/*
=======================================
    马哈拉诺比斯距离
=======================================
*/
CR_API fpxx_t
distance_mahalanobis_arr (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ uint_t          nx,
  __CR_IN__ fpxx_t          ey,
  __CR_IN__ fpxx_t          sdy
    )
{
    uint_t  idx;
    fpxx_t  dlt, sum;

    if (sdy <= 0)
        return (CR_PHY_INV);
    sum = 0;
    for (idx = 0; idx < nx; idx++) {
        dlt = x[idx] - ey;
        sum += dlt * dlt;
    }
    return (XSQRT(sum) / sdy);
}

/*
=======================================
    马哈拉诺比斯距离
=======================================
*/
CR_API fpxx_t
distance_mahalanobis_lst (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ uint_t          nx,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          ny
    )
{
    fpxx_t  ey, sdy;

    ey = statistics(y, ny, NULL, &sdy);
    return (distance_mahalanobis_arr(x, nx, ey, sdy));
}

/*
=======================================
    马哈拉诺比斯计算准备
=======================================
*/
CR_API void_t
distance_mahalanobis_prep (
  __CR_OT__ fpxx_t*         resid,
  __CR_IN__ const fpxx_t*   meas,
  __CR_IN__ const fpxx_t*   base,
  __CR_IN__ uint_t          times,
  __CR_IN__ uint_t          count
    )
{
    uint_t  ii, jj;

    /* 多次重复测量, 逐点减基准 */
    for (ii = 0; ii < times; ii++)
    for (jj = 0; jj < count; jj++)
        resid[ii * count + jj] = meas[ii * count + jj] - base[jj];
}

/*
=======================================
    马哈拉诺比斯距离计算标定
=======================================
*/
CR_API fpxx_t*
distance_mahalanobis_calib (
  __CR_IN__ const fpxx_t*   resid,
  __CR_IN__ uint_t          times,
  __CR_IN__ uint_t          count,
  __CR_IN__ fpxx_t          delta,
  __CR_OT__ fpxx_t*         mean,
  __CR_OT__ fpxx_t*         covm
    )
{
    fpxx_t  ss, di, *mu, *ll;
    uint_t  ii, jj, kk, cnts2;

    if (times <= count)
        return (NULL);
    cnts2 = count * count;
    mu = mem_talloc(count, fpxx_t);
    ll = mem_talloc(cnts2, fpxx_t);
    if (mu == NULL || ll == NULL) {
        TRY_FREE(mu);
        TRY_FREE(ll);
        return (NULL);
    }

    /* ① 列均值: 诊断量 */
    mem_zero(mu, count * sizeof(fpxx_t));
    for (ii = 0; ii < times; ii++)
    for (jj = 0; jj < count; jj++)
        mu[jj] += resid[ii * count + jj];
    for (ii = 0; ii < count; ii++)
        mu[ii] /= (fpxx_t)times;

    /* 显著非 0 → 先修零点/基准 */
    if (mean != NULL)
        mem_cpy(mean, mu, count * sizeof(fpxx_t));

    /* ② 协方差 Σ: 中心化 + 有偏 / times */
    mem_zero(ll, cnts2 * sizeof(fpxx_t));
    for (kk = 0; kk < times; kk++)
    for (ii = 0; ii < count; ii++) {
        di = resid[kk * count + ii] - mu[ii];
        for (jj = 0; jj <= ii; jj++)
            ll[ii * count + jj] += di * (resid[kk * count + jj] - mu[jj]);
    }
    for (ii = 0; ii < count; ii++) {
        for (jj = 0; jj <= ii; jj++) {
            ll[ii * count + jj] /= (fpxx_t)times;
            ll[jj * count + ii] = ll[ii * count + jj];
        }
    }
    /* 协方差矩阵, 仅作诊断/自检 */
    if (covm != NULL)
        mem_cpy(covm, ll, cnts2 * sizeof(fpxx_t));
    mem_free(mu);

    /* ③ Cholesky 原地覆盖下三角 (上三角残留不再被读) */
    for (ii = 0; ii < count; ii++) {
        for (jj = 0; jj <= ii; jj++) {
            ss = ll[ii * count + jj];
            for (kk = 0; kk < jj; kk++)
                ss -= ll[ii * count + kk] * ll[jj * count + kk];
            if (ii == jj)
            {
                /* Σ 非正定 */
                if (ss <= delta) {
                    mem_free(ll);
                    return (NULL);
                }
                ll[ii * count + ii] = XSQRT(ss);
            }
            else {
                ll[ii * count + jj] = ss / ll[jj * count + jj];
            }
        }
    }
    return (ll);
}

/*
=======================================
    马哈拉诺比斯距离的平方
=======================================
*/
CR_API fpxx_t
distance_mahalanobis_xy2 (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          count,
  __CR_IN__ const fpxx_t*   chol,
  __CR_IO__ fpxx_t*         dists
    )
{
    uint_t  ii, jj;
    fpxx_t  ss, d2;
    fpxx_t* zz = dists;

    if (zz == NULL) {
        zz = mem_talloc(count, fpxx_t);
        if (zz == NULL)
            return (CR_PHY_INV);
    }
    for (ii = 0; ii < count; ii++) {
        ss = x[ii] - y[ii];
        for (jj = 0; jj < ii; jj++)
            ss -= chol[ii * count + jj] * zz[jj];
        zz[ii] = ss / chol[ii * count + ii];
    }
    d2 = 0;
    for (ii = 0; ii < count; ii++)
        d2 += zz[ii] * zz[ii];
    if (dists == NULL)
        mem_free(zz);
    return (d2);
}

/*
=======================================
    DTW 距离
=======================================
*/
CR_API fpxx_t
distance_dtw (
  __CR_IN__ const fpxx_t*   x,
  __CR_IN__ uint_t          nx,
  __CR_IN__ const fpxx_t*   y,
  __CR_IN__ uint_t          ny,
  __CR_OT__ uint_t**        path,
  __CR_OT__ uint_t*         count
    )
{
    fpxx_t  *d0, *d1, tt[3];
    uint_t  *road, ii, jj, kk, mm;
    uint_t  *rett, nn, nbpl = nx + 1;
    uint_t  size = nbpl * (ny + 1);

    /* 初始化矩阵 */
    d0 = mem_talloc(size, fpxx_t);
    if (d0 == NULL)
        return (CR_PHY_INV);
    d0[0] = 0;
    for (ii = 0; ii < nx; ii++)
        d0[(ii + 1)] = CR_LARGX;
    for (ii = 0; ii < ny; ii++)
        d0[(ii + 1) * nbpl] = CR_LARGX;
    d1 = &d0[nbpl + 1];

    /* 计算距离图 */
    for (ii = 0; ii < ny; ii++)
    for (jj = 0; jj < nx; jj++)
        d1[ii * nbpl + jj] = XABS(x[jj] - y[ii]);

    /* 计算最短距离 */
    for (ii = 0; ii < ny; ii++)
    for (jj = 0; jj < nx; jj++) {
        kk = ii * nbpl;
        tt[0] = d0[kk + jj];
        tt[1] = d0[kk + jj + 1];
        tt[2] = d0[kk + nbpl + jj];
        if (tt[0] > tt[1])
            tt[0] = tt[1];
        if (tt[0] > tt[2])
            tt[0] = tt[2];
        d1[ii * nbpl + jj] += tt[0];
    }

    /* 生成回溯路径 */
    if (path != NULL && count != NULL) {
        road = mem_talloc((nx + ny) * 2, uint_t);
        if (road == NULL) {
            mem_free(d0);
            return (CR_PHY_INV);
        }
        ii = ny - 1;
        jj = nx - 1;
        road[0] = jj;
        road[1] = ii;
        nn = 2;
        while (ii > 0 || jj > 0) {
            kk = ii * nbpl;
            tt[0] = d0[kk + jj];
            tt[1] = d0[kk + jj + 1];
            tt[2] = d0[kk + nbpl + jj];
            mm = 0;
            if (tt[0] > tt[1]) {
                tt[0] = tt[1];
                mm = 1;
            }
            if (tt[0] > tt[2]) {
                tt[0] = tt[2];
                mm = 2;
            }

            if (mm == 0) {
                ii--;
                jj--;
            }
            else
            if (mm == 1) {
                ii--;
            }
            else {
                jj--;
            }
            road[nn++] = jj;
            road[nn++] = ii;
        }

        /* 调整路径顺序 */
        rett = mem_talloc(nn, uint_t);
        if (rett == NULL) {
            mem_free(road);
            mem_free(d0);
            return (CR_PHY_INV);
        }
        *count = kk = nn / 2;
        for (ii = 0; ii < kk; ii++) {
            jj = kk - 1 - ii;
            rett[ii * 2 + 0] = road[jj * 2 + 0];
            rett[ii * 2 + 1] = road[jj * 2 + 1];
        }
        *path = rett;
        mem_free(road);
    }

    /* 返回结果 */
    tt[0] = d0[size - 1];
    mem_free(d0);
    return (tt[0]);
}

/*
=======================================
    归一化概率分布 (非负向量)
=======================================
*/
CR_API void_t
divergence_unique (
  __CR_IO__ fpxx_t* p,
  __CR_IO__ fpxx_t* q,
  __CR_IN__ uint_t  count
    )
{
    uint_t  idx;
    fpxx_t  sum1 = 0;
    fpxx_t  sum2 = 0;

    for (idx = 0; idx < count; idx++) {
        if (p[idx] > 0) sum1 += p[idx];
        if (q[idx] > 0) sum2 += q[idx];
    }
    if (sum1 > 0) {
        sum1 = 1 / sum1;
        for (idx = 0; idx < count; idx++)
            p[idx] *= sum1;
    }
    if (sum2 > 0) {
        sum2 = 1 / sum2;
        for (idx = 0; idx < count; idx++)
            q[idx] *= sum2;
    }
}

/*
=======================================
    KL 散度计算 (p||q)
=======================================
*/
CR_API fpxx_t
divergence_kl (
  __CR_IN__ const fpxx_t*   p,      /* 归一化后 */
  __CR_IN__ const fpxx_t*   q,      /* 归一化后 */
  __CR_IN__ uint_t          count
    )
{
    uint_t  idx;
    fpxx_t  sum = 0;

    for (idx = 0; idx < count; idx++) {
        if (p[idx] <= 0 || q[idx] <= 0) {
            if (p[idx] > 0)
                return (CR_LARGX);
            continue;
        }
        sum += p[idx] * XLOGE(p[idx] / q[idx]);
    }
    return (sum);
}

/*****************************************************************************/
/* _________________________________________________________________________ */
/* uBMAzRBoAKAHaACQD6FoAIAPqbgA/7rIA+5CM9uKw8D4Au7u7mSIJ0t18mYz0mYz9rAQZCgHc */
/* wRIZIgHZovGBXUAZg+v0GbB+gRmgcJ7BAAAisIlAwB1Av7LSHUC/s9IdQL+w0h1Av7HZkZmgf */
/* 4JLgIAdb262gPsqAh0+zP/uQB9ZYsFZYktq+L3sMi/AAK7gAKJAUtLdfq5IANXvT8BiQzfBIv */
/* FLaAAweAEmff53wb+Adjx3kQE2xwy5Io8ithkigcFgACJBN8E3sneNvwB2xyLHDkdfA2JHSyA */
/* adtAAQPdZYgHR0dNdbZfSYP5UHWr/kQEtAHNFg+Eef/DWAKgDw== |~~~~~~~~~~~~~~~~~~~ */
/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ >>> END OF FILE <<< */
/*****************************************************************************/
