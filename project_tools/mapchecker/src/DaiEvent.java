/*
 * DaiEvent.java
 *
 * Created on 10 May 2007, 14:32
 *
 * To change this template, choose Tools | Template Manager
 * and open the template in the editor.
 */

package Mapchecker;

/**
 *
 * @author Jeff
 */
public class DaiEvent
{
    private int     envLevel;
    private String  envDesc;
    private int     x;
    private int     y;
    private int     subType;
    private String  script;
    private boolean absPath;
    
    /** Creates a new instance of DaiEvent */
    public DaiEvent(int pEL, String pED, int pX, int pY, int pST, String pS, boolean pAbs)
    {
        envLevel = pEL;
        envDesc  = pED;
        x        = pX;
        y        = pY;
        subType  = pST;
        script   = pS;
        absPath  = pAbs;
    }
    
    public int getEnvLevel()
    {
        return envLevel;
    }

    public String getEnvDesc()
    {
        return envDesc;
    }

    public int getX()
    {
        return x;
    }

    public int getY()
    {
        return y;
    }

    public int getSubType()
    {
        return subType;
    }

    public String getScriptPath()
    {
        return script;
    }
    
    public boolean isAbs()
    {
        return absPath;
    }
    
}
