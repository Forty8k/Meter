// AirwindowsUI by Chris Johnson
// Initial seed code for the meter created by Paul Walker on 8/23/21.
#include "AirwindowsUI.h"
#ifndef M_PI
#  define M_PI (3.14159265358979323846)
#endif
#ifndef M_PI_2
#  define M_PI_2 (1.57079632679489661923)
#endif

//Everything that is SCORED lives here and runs exactly once per audio window, as the window arrives (not while painting). The painting
//only reads the results. That keeps the scores, grades, tone bar and hints independent of the window size and the redraw rate.
//The formulas for the per-column numbers must match the ones the painting uses to draw the dots.
AirwindowsMeter::ColumnMetrics AirwindowsMeter::columnMetrics(unsigned long col) const
{
    ColumnMetrics m;
    m.peakL = dataPL[col] * 200.0f;
    m.peakR = dataPR[col] * 200.0f;
    m.slewL = sqrt(dataSL[col])*300.0f;
    m.slewR = sqrt(dataSR[col])*300.0f;
    m.meterZeroL = (sqrt(dataZL[col])*6.0f)-6.0f;
    if (m.meterZeroL > 192.0f) m.meterZeroL = 192.0f;
    m.bassL = fmin((sqrt(m.meterZeroL)*16.2f)-20.0f,199.0f);
    m.meterZeroR = (sqrt(dataZR[col])*6.0f)-6.0f;
    if (m.meterZeroR > 192.0f) m.meterZeroR = 192.0f;
    m.bassR = fmin((sqrt(m.meterZeroR)*16.2f)-20.0f,199.0f);
    m.psDotSizeL = (dataPL[col]*64.0f) / (fabs((m.peakL*0.945433426957143f)-m.slewL)+6.18033988749894f);
    m.slewDotSizeL = (m.psDotSizeL > 0.0f ? sin(0.1618f/m.psDotSizeL)*6.18f : 0.0f)+(sqrt(m.slewL)*0.1618f);
    m.bassDotSizeL = sqrt(m.meterZeroL*0.1f*dataPL[col]);
    m.psDotSizeR = (dataPR[col]*64.0f) / (fabs((m.peakR*0.945433426957143f)-m.slewR)+6.18033988749894f);
    m.slewDotSizeR = (m.psDotSizeR > 0.0f ? sin(0.1618f/m.psDotSizeR)*6.18f : 0.0f)+(sqrt(m.slewR)*0.1618f);
    m.bassDotSizeR = sqrt(m.meterZeroR*0.1f*dataPR[col]);
    return m;
}

//The quiet fade: 1 = loud enough to count, 0 = silent. Fixed level: full at a peak position of 25 (-36 dBFS). Relative: the same, measured against the track's own
//recent ceiling (a ceiling at or above a typical master's counts as the master, so loud material reads exactly as before), so a quiet stem or rough mix fades like a master.
float AirwindowsMeter::relativeQuiet(float p) const
{
    if (lab.relativeGates > 0.5f && massCeil > 0.0f) {
        const float ceilP = fmax(fmin(massCeil/200.0f, 0.94f), 0.05f);
        return fmin(p*8.0f*0.94f/ceilP, 1.0f);
    }
    return fmin(p*8.0f, 1.0f);
}

//SETTINGS FROM THE ANALYSER'S hintLAB: how the readings are measured (always from the file), and where each swing bar's balance point and ends sit (taken over once per export,
//so a project made before the export follows it, and what you change here afterwards stays). A new export switches hintLAB back on.
void AirwindowsMeter::takeLabTuning()
{
    const juce::File f = LabTuning::file(); hintLabFile = f.existsAsFile();
    if (hintLabDisabled && hintLabFile && f.getLastModificationTime() != labOffTime) hintLabDisabled = false;
    if (hintLabDisabled) return;
    lab.reloadIfChanged();
    if (!lab.tuneFresh) return;
    lab.tuneFresh = false;
    const juce::int64 stamp = lab.loadedTime.toMilliseconds();
    if (stamp == labApplied) return;
    labApplied = stamp;
    for (int i = 0; i < kTuneCount; ++i) if (lab.hasTune[i]) tune[i] = lab.tuneVal[i];
}

void AirwindowsMeter::switchHintLab()
{
    hintLabDisabled = !hintLabDisabled;
    if (hintLabDisabled) { //back to the factory readings, and the factory balance points that go with them
        labOffTime = LabTuning::file().getLastModificationTime(); lab = LabTuning(); labApplied = 0;
        for (int i = 0; i < kTuneCount; ++i) if (fromLab(i)) tune[i] = tuneDefault[i];
    } else takeLabTuning();
}

void AirwindowsMeter::scoreColumn(unsigned long col)
{
    if (++labCheckCounter >= 24) {labCheckCounter = 0; takeLabTuning();} //about once a second
    const ColumnMetrics m = columnMetrics(col);
    const float peakL = m.peakL, peakR = m.peakR, slewL = m.slewL, slewR = m.slewR, bassL = m.bassL, bassR = m.bassR;
    const float psDotSizeL = m.psDotSizeL, psDotSizeR = m.psDotSizeR;
    const float slewDotSizeL = m.slewDotSizeL, slewDotSizeR = m.slewDotSizeR;
    const float bassDotSizeL = m.bassDotSizeL, bassDotSizeR = m.bassDotSizeR;
    //clip length, as the drawing tracks it: clipping peaks shorten the allowed length, escalating when both channels clip
    if (peakL > 197.0f) {
        scoreSustainedClip *= 0.99f;
        if (peakR > 197.0f) scoreSustainedClip *= 0.975f;
    } else scoreSustainedClip = 180.0f;
    if (peakR > 197.0f) {
        scoreSustainedClip *= 0.99f;
        if (peakL > 197.0f) scoreSustainedClip *= 0.975f;
    } else scoreSustainedClip = 180.0f;
        {
            backR[col] = (float)storeR;
            backG[col] = (float)storeG;
            backB[col] = (float)storeB; //RGB backdrop for text
            {   //PER-METER TONE: the same three scores the tone color is made from, kept separately for each meter
                const float scoreMax = (float)fmax(fmax(outputR, outputG), fmax(outputB, 0.000001));
                const float ratioZ = (float)(outputG/scoreMax); //zero crosses
                const float ratioP = (float)(outputB/scoreMax); //peaks
                const float ratioS = (float)(outputR/scoreMax); //slews
                const float quietGate = lab.relativeGates > 0.5f ? relativeQuiet(fmax(fmax(dataPL[col], dataPR[col]), fmax(dataSL[col], dataSR[col])))
                                                                 : (float)fmin(outputVol*outputVol*8.0, 1.0); //quiet passages fade to neutral, as the tone color does (relative to the track's ceiling, or the fixed level)
                quietNow = quietGate;
                devZ[col] = (ratioZ - (ratioP+ratioS)*0.5f) * quietGate;
                devP[col] = (ratioP - (ratioZ+ratioS)*0.5f) * quietGate;
                devS[col] = (ratioS - (ratioZ+ratioP)*0.5f) * quietGate;
            }
            {   //LIVE HINT DETECTORS (full-level values, never the trimmed display). Position 0-200 is how far up the meter's good zone a dot sits.
                //Windows below about -18 dB (peak position under 70) are skipped by every hint: silence reads as the deepest bass (no zero crossings) and
                //as "never reaching the top", so quiet gaps, breaks and fades would otherwise bend the averages.
                const float avgRate = 0.01f + 0.07f*tune[8]; //how fast the hint averages move (the hint speed control)
                //FOUNDATION and DYNAMICS. They have their own quiet gate, relative to the track's recent ceiling (about 18 dB under it, and the ceiling falls back in about 4 seconds),
                //so a rough mix, a normalised track and a full master read on the same scale.
                {
                    const float topPeakM = fmax(peakL, peakR);
                    if (topPeakM > 8.0f) {
                        if (topPeakM > massCeil) massCeil += (topPeakM - massCeil) * lab.ceilRise; else massCeil -= (massCeil - topPeakM) * lab.ceilFall;
                        if (topPeakM > lab.gateRatio()*massCeil) {
                            //the reference level: the running mean peak (in dB) plus 4.5 dB, which is where a typical master's ceiling sits above its mean peak, so the scale stays where it was.
                            //Before the mean has started, the ceiling stands in for it.
                            const float refLevel = spreadInit ? 200.0f*powf(10.0f, (spreadMean + lab.refOffsetDb)/40.0f) : massCeil;
                            const float refFloor = lab.refTarget/lab.fMax; //(40 when fMax is 4: a quiet track can be brought up by at most fMax)
                            detailF = fmin(fmax(lab.refTarget/fmax(refLevel, refFloor), 1.0f), lab.fMax); //the same for Detail, but a loud track is left as it is
                            //FOUNDATION (static <-> busy): how much the low end moves about. The bass position of each window (the zero-cross meter, 0-199, higher = lower notes) against its
                            //own slow average: one held note is a flat line (0, static), a cloud of notes and kicks sits in the middle, a low end that never settles reads high (busy).
                            //Each window counts by its level against the track's own ceiling, so gaps do not count and the reading does not depend on how loud the track is.
                            const float winLevel = fmin(topPeakM/fmax(massCeil, 1.0f), 1.0f), winWeight = winLevel*winLevel, bassNow = 0.5f*(bassL + bassR);
                            if (!moveInit) {moveMean = bassNow; moveInit = true;}
                            const float stray = fabsf(bassNow - moveMean);
                            moveNum += (winWeight*fmin(stray, 1.5f*lab.moveRange) - moveNum) * avgRate; //(capped: one leap to a new section is not a busy low end)
                            moveDen += (winWeight - moveDen) * avgRate;
                            moveLow += ((bassNow > 95.0f ? winWeight : 0.0f) - moveLow) * avgRate; //the share of windows with a low end at all (under 250 Hz)
                            moveMean += (bassNow - moveMean) * lab.followRate * (stray > lab.moveRange ? 3.0f : 1.0f); //catches up quickly when the song moves to a new place
                            const float moveNow = moveNum/fmax(moveDen, 1.0e-6f), present = fmin(4.0f*moveLow/fmax(moveDen, 1.0e-6f), 1.0f); //(a soloed hi-hat has no low end to judge: neutral)
                            hintUpperAvg[0] = 0.5f + (fmin(moveNow/lab.moveRange, 1.0f) - 0.5f)*present;
                            //DYNAMICS (spread): how far each window's peak lands from the slow mean peak level, in dB (the peak position is a square root of the level, so 40 per decade).
                            //Peaks that swing about give a wide spread (headroom, undercompressed). Peaks that all land in the same place give none (squashed). Level does not matter.
                            const float dbNow = 40.0f*log10f(fmax(topPeakM, 1.0f)/200.0f);
                            if (!spreadInit) {spreadMean = dbNow; spreadInit = true;}
                            else {
                                spreadAvg += (fabsf(dbNow - spreadMean) - spreadAvg) * avgRate;
                                spreadMean += (dbNow - spreadMean) * lab.followRate;
                            }
                            hintUpperAvg[1] = 1.0f - fmin(spreadAvg/lab.dynRangeDb, 1.0f); //the live dynamics reading, 0 = peaks swing 8 dB or more, 1 = a flat line
                        }
                    }
                }
                //SLEWS are judged by the dot colours, the meter's own balance measure: red = slews well ahead of peaks, green/teal = peaks well
                //ahead. (Overflow bars and a high beam are normal on loud, well balanced masters, so they are not used.)
                //Level match for Detail's dot test: the track is read as if it sat at the reference level, so a quiet stem is judged like a loud master. The scale is in
                //meter positions (the square root of the amplitude), so everything that is a peak or a slew position is multiplied by it. A loud track is left as it is.
                const float fd = lab.detailLevelComp > 0.5f ? detailF : 1.0f;
                const float peakLd = peakL*fd, peakRd = peakR*fd, slewLd = slewL*fd, slewRd = slewR*fd;
                const float psLd = fd == 1.0f ? psDotSizeL : (dataPL[col]*fd*64.0f) / (fabs((peakLd*0.945433426957143f)-slewLd)+6.18033988749894f);
                const float psRd = fd == 1.0f ? psDotSizeR : (dataPR[col]*fd*64.0f) / (fabs((peakRd*0.945433426957143f)-slewRd)+6.18033988749894f);
                const float redNow = ((psLd <= 1.0f && slewLd > peakLd) ? 0.5f : 0.0f) + ((psRd <= 1.0f && slewRd > peakRd) ? 0.5f : 0.0f);
                const float greenNow = ((psLd <= 1.0f && slewLd <= peakLd) ? 0.5f : 0.0f) + ((psRd <= 1.0f && slewRd <= peakRd) ? 0.5f : 0.0f);
                //quiet gaps between notes say nothing about balance. The gate sits about 18 dB under the track's recent ceiling (detailGate 70 of a ceiling at 200), so it follows the level
                const float gateScale = (lab.relativeGates > 0.5f && massCeil > 0.0f) ? fmin(massCeil/200.0f, 1.0f) : 1.0f;
                if (fmax(peakL, peakR) > lab.detailGate*gateScale) { //quiet gaps between notes (peak below about -18 dB) say nothing about balance, so they are skipped
                    //Consecutive windows count more: a lone hi-hat hit is often fine, a sustained run is not. A lone window counts 40%, rising to full over 8 in a row, and an off window only halves the run.
                    hintRedRun = (redNow > 0.5f) ? hintRedRun + 1.0f : hintRedRun*0.5f; //a single off window halves the run instead of ending it
                    hintGreenRun = (greenNow > 0.5f) ? hintGreenRun + 1.0f : hintGreenRun*0.5f;
                    const float redRamp = lab.lone + (1.0f - lab.lone)*fmin(hintRedRun / lab.runLength, 1.0f); //a lone hot window counts 40%, a run of 8 in a row counts fully
                    //meterDARK's Detail settings (0 = stock). Fill gate: a lone bright window (the one before was not) counts for less, more so the higher it sits.
                    const float redUp = fmin(fmax((redNow > 0.0f ? fmax(slewLd > peakLd ? slewLd : 0.0f, slewRd > peakRd ? slewRd : 0.0f) : 0.0f)/200.0f, 0.0f), 1.0f);
                    const float gateMult = (redNow > 0.0f && !hintRedPrev) ? 1.0f - 0.6f*tune[7]*redUp : 1.0f;
                    hintRedPrev = redNow > 0.0f;
                    const float redWeighted = redNow * redRamp * gateMult;
                    const float greenRamp = lab.lone + (1.0f - lab.lone)*fmin(hintGreenRun / lab.runLength, 1.0f);
                    const float greenWeighted = greenNow * greenRamp;
                    //Detail decay: once the brightness stops, the bright reading falls up to five times faster
                    hintRedAvg += (redWeighted - hintRedAvg) * avgRate * (redWeighted < hintRedAvg ? 1.0f + 4.0f*tune[6] : 1.0f);
                    hintGreenAvg += (greenWeighted - hintGreenAvg) * avgRate;
                    hintWidthAvg += ((redWeighted + greenWeighted) - hintWidthAvg) * avgRate; //how much of the time the dots are not neutral
                }
                //DARK <-> BRIGHT: one reading. Bright (red) share minus dark (green) share, swung by tiltGain around the middle: 0 = dark, 0.5 = balanced, 1 = bright.
                hintUpperAvg[2] = fmin(fmax(0.5f + 0.5f*lab.tiltGain*(hintRedAvg - hintGreenAvg - lab.tiltCentre), 0.0f), 1.0f);
            }
        }
        updateHints();
        for (int k = 0; k < 3; ++k) { //the colour bars, slightly smoothed
            const float dv = k == 0 ? devZ[col] : (k == 1 ? devP[col] : devS[col]);
            barNow[k] += (dv - barNow[k]) * 0.12f;
            barDev[k][col] = barDev[k][col+1] = barNow[k];
        }
        //the grade's own history (0 = none yet), and the balance of the moment. The grade is a running total since you pressed play: it starts flattering and settles, so it is no picture of now.
        dataGrade[col] = dataGrade[col+1] = (clockSec > 3.0 && std::isfinite(numberScore) && numberScore > 0.0) ? (float)fmin(numberScore, 1.0e6) : 0.0f;
        if (clockSec > 6.0 && backK[col] > 0.0f && std::isfinite(backK[col])) { //(his meter needs a few seconds to settle after the start, and flatters until then)
            const float v = powf(backK[col], 0.618034f); balanceNow = balanceNow < 0.0f ? v : balanceNow + (v - balanceNow)*0.02f;}
        dataBalance[col] = dataBalance[col+1] = balanceNow;
        updateGradeDot();
        //(the grades and the tone colour come from Chris's own meter, run once per window underneath: see PluginEditor::idle)

}

void AirwindowsMeter::updateGradeDot()
{
    const float grade = dataGrade[dataPosition];
    if (grade > 0.0f) {
        const float now = logf(fmax(grade, 1.0f));
        const float then = trendCount == 0 ? now : trendLog[(size_t)(trendCount < trendSpan ? 0 : trendCount % trendSpan)];
        trendLog[(size_t)(trendCount % trendSpan)] = now; ++trendCount;
        //the grade is a running total, so it moves less the longer you play: what counts as a move shrinks with it
        const float step = fmax(0.015f, 0.04f*fmin(1.0f, 45.0f/(float)fmax(clockSec, 1.0))), change = then - now;
        gradeThen = expf(then); gradeMove = fabsf(change)/step; gradeFast = fabsf(change) > 0.12f;
        if (gradeMove > 1.0f) gradeDir = change > 0.0f ? 1 : -1;
    }
    //the ring: a section has to be clearly worse than the one shown before it takes over, and the time out drains away three times as fast as it builds
    static const int idx[3][3] = {{0, 9, 1}, {2, 11, 3}, {4, 18, 5}};
    float past[3];
    for (int k = 0; k < 3; ++k) {
        const float off = hintUpperAvg[k] - tune[idx[k][1]]; past[k] = hintState[k] == 0 ? 0.0f : fabsf(off)/fmax(tune[idx[k][off < 0.0f ? 0 : 2]], 0.02f);
        if (quietNow > 0.5f) outFor[k] = hintState[k] != 0 ? fmin(outFor[k] + 0.0427f, 30.0f) : fmax(outFor[k] - 0.128f, 0.0f); //(a quiet gap changes nothing)
    }
    if (quietNow <= 0.5f) return;
    if (needsWork >= 0 && past[needsWork] <= 0.0f) needsWork = -1;
    for (int k = 0; k < 3; ++k) if (past[k] > 0.0f && (needsWork < 0 || past[k] > past[needsWork]*1.25f)) needsWork = k;
}

//THE SWING BARS' ENDS: each section is judged on its own against its own balance point (tune controls, see AirwindowsUI.h). Past the low or high mark the strip lights up.
//It leaves a little before it entered, so nothing flickers, and quiet passages fade out.
void AirwindowsMeter::updateHints()
{
    static const int idx[3][3] = {{0, 9, 1}, {2, 11, 3}, {4, 18, 5}}; //low distance, balance point, high distance
    const float quietGate = lab.relativeGates > 0.5f ? quietNow : (float)fmin(outputVol*outputVol*8.0, 1.0);
    for (int k = 0; k < 3; ++k) {
        const float low = tune[idx[k][1]] - tune[idx[k][0]], high = tune[idx[k][1]] + tune[idx[k][2]], v = hintUpperAvg[k];
        int& state = hintState[k];
        if (state == 1 && v <= high - lab.keepWeight) state = 0;
        if (state == -1 && v >= low + lab.keepWeight) state = 0;
        if (v > high) state = 1; else if (state == 0 && v < low) state = -1;
        if (state != 0) hintSide[k] = state; //(keeps its side while it fades out)
        hintOpacity[k] += ((state != 0 ? quietGate : 0.0f) - hintOpacity[k]) * 0.15f;
    }
}
