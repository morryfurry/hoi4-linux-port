import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.disassemble.Disassembler;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;

public class DecompTargets extends GhidraScript {
    @Override
    public void run() throws Exception {
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        Disassembler dis = Disassembler.getDisassembler(currentProgram, monitor, null);
        for (String s : getScriptArgs()) {
            String[] p = s.split(":");
            long a = Long.parseLong(p[0], 16) + currentProgram.getImageBase().getOffset();
            long size = p.length > 1 ? Long.parseLong(p[1], 16) : 0;
            Address start = toAddr(a);
            if (size > 0) {
                Address end = toAddr(a + size - 1);
                AddressSet set = new AddressSet(start, end);
                dis.disassemble(start, set);
                Address cur = start;
                while (cur.compareTo(end) <= 0) {
                    Instruction ins = getInstructionAt(cur);
                    if (ins == null) {
                        dis.disassemble(cur, set);
                        ins = getInstructionAt(cur);
                        if (ins == null) { cur = cur.add(1); continue; }
                    }
                    cur = ins.getAddress().add(ins.getLength());
                }
            }
            Function f = getFunctionAt(start);
            if (f == null) f = createFunction(start, null);
            if (f == null) { println("NOFUNC " + s); continue; }
            println("=== FUNC " + s + " imgbase=0x" + Long.toHexString(currentProgram.getImageBase().getOffset()) + " name=" + f.getName() + " body=" + f.getBody().getNumAddresses());
            DecompileResults r = di.decompileFunction(f, 120, monitor);
            if (!r.decompileCompleted()) {
                println("DECOMP_FAIL " + s + " " + r.getErrorMessage());
                continue;
            }
            println(r.getDecompiledFunction().getC());
        }
        di.dispose();
    }
}
