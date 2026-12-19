package kami.engine;

/**
 * Cau noi Java <-> lib C++ (libkamiengine.so) cua engine Co Tuong Kami (v21: chi dung C++, khong con engine JS).
 *
 * Quy uoc:
 *  - Ban co: chuoi 90 ky tu, hang 0 (quan DEN, chu thuong) -> hang 9 (quan DO, chu hoa), moi hang 9 cot.
 *    R N B A K C P = Do (Xe Ma Tuong Si Tuong-soai Phao Tot), r n b a k c p = Den, '.' hoac ' ' = trong.
 *  - Nuoc di: so nguyen = from | (to << 7), o = hang*9 + cot.  Dung pack()/unpack*().
 *  - GOI search() TREN LUONG NEN (Thread), KHONG goi tren UI thread. stop() goi duoc tu luong khac.
 */
public final class KamiEngine {
    public static final String VERSION = "v24";
    private static boolean loaded = false;
    private static boolean ok = false;

    /** Goi 1 lan luc khoi dong. Tra ve false neu khong nap duoc .so (app v21 khong co engine du phong: se bao "chua nap engine C++"). */
    public static synchronized boolean init() {
        if (!loaded) {
            loaded = true;
            try { System.loadLibrary("kamiengine"); nInit(); ok = true; }
            catch (Throwable t) { ok = false; }
        }
        return ok;
    }
    public static boolean isReady() { return ok; }

    public static final class Result {
        public int move;        // nuoc di dong goi (from|to<<7); 0 neu khong co
        public int depth;       // do sau hoan tat
        public double score;    // diem (theo phe vua di), don vi "centipawn" cua engine
        public double nodes;
        public boolean only;    // chi co 1 nuoc hop le
        public int ponder;      // nuoc ponder (0 = khong co)
        public double ms;
    }

    /** Lich su lap nuoc (tuong ung _RH/_RH2/_RCH/_RCP/_REPN cua ban JS). Co the de null => tat luat lap. */
    public static final class Rep {
        public int n;           // = so nuoc da di
        public int[] h1, h2;    // zobrist 2x32 cua vi tri 0..n (cung bang Z cua JS)
        public byte[] chk, cap; // chk[j]=1 neu ben vua di dang chieu; cap[j]=1 neu nuoc vao vi tri j la an quan
    }

    public static int pack(int r1, int c1, int r2, int c2) { return (r1 * 9 + c1) | ((r2 * 9 + c2) << 7); }
    public static int fromRow(int m) { return (m & 127) / 9; }
    public static int fromCol(int m) { return (m & 127) % 9; }
    public static int toRow(int m)   { return (m >> 7) / 9; }
    public static int toCol(int m)   { return (m >> 7) % 9; }

    public static String boardToString(char[][] b) {
        StringBuilder sb = new StringBuilder(90);
        for (int r = 0; r < 10; r++) for (int c = 0; c < 9; c++) { char ch = b[r][c]; sb.append(ch == 0 || ch == ' ' ? '.' : ch); }
        return sb.toString();
    }
    public static String boardToString(String[][] b) {
        StringBuilder sb = new StringBuilder(90);
        for (int r = 0; r < 10; r++) for (int c = 0; c < 9; c++) { String s = b[r][c]; sb.append(s == null || s.isEmpty() || s.equals(" ") ? '.' : s.charAt(0)); }
        return sb.toString();
    }

    /**
     * Tim nuoc. pen[i] = diem phat cho moves[i] (hoac null). hmv/hsc/d0 = goi y tu khai cuon (0 neu khong co).
     * ply = so nuoc da di cua van (quyet dinh giai doan khai cuoc trong ham danh gia).
     */
    public static Result search(String board, boolean red, int[] moves, int[] pen, int maxDepth, int capMs,
                                int d0, int hintMove, double hintScore, int ply, Rep rep) {
        if (!ok) return null;
        double[] r = (rep == null)
            ? nSearch(board, red, moves, pen, maxDepth, capMs, d0, hintMove, hintScore, ply, -1, null, null, null, null)
            : nSearch(board, red, moves, pen, maxDepth, capMs, d0, hintMove, hintScore, ply, rep.n, rep.h1, rep.h2, rep.chk, rep.cap);
        if (r == null) return null;
        Result o = new Result();
        o.move = (int) r[0]; o.depth = (int) r[1]; o.score = r[2]; o.nodes = r[3];
        o.only = r[4] != 0; o.ponder = (int) r[5]; o.ms = r[6];
        return o;
    }
    public static boolean moveSafe(String board, boolean red, int move, int capMs, int ply, Rep rep) {
        if (!ok) return true;
        return rep == null ? nMoveSafe(board, red, move, capMs, ply, -1, null, null, null, null)
                           : nMoveSafe(board, red, move, capMs, ply, rep.n, rep.h1, rep.h2, rep.chk, rep.cap);
    }
    public static int[] legalMoves(String board, boolean red) { return ok ? nLegal(board, red) : null; }
    public static long perft(String board, boolean red, int depth) { return ok ? nPerft(board, red, depth) : -1; }
    /** Diem tinh theo goc nhin DO (+ = Do hon), chk: -1 tu tinh, 0/1 ep. */
    public static double eval(String board, boolean red, int ply, int chk) { return ok ? nEval(board, red, ply, chk) : 0; }
    /** Diem tinh goc nhin Do (khong tinh chieu) - dung cho giao dien; khong bi chan khi dang tim nuoc. */
    public static double evalRed(String board, int ply) { return ok ? nEvalRed(board, ply) : 0; }
    public static void stop() { if (ok) nStop(); }
    public static void resetStop() { if (ok) nResetStop(); }
    /** Tim 1 luong tren worker rieng wid>=1 (cho ponder song song). */
    public static Result searchW(int wid, String board, boolean red, int[] moves, int maxDepth, int capMs, int ply) {
        if (!ok) return null;
        double[] r = nSearchW(wid, board, red, moves, maxDepth, capMs, ply);
        if (r == null) return null;
        Result o = new Result(); o.move = (int) r[0]; o.depth = (int) r[1]; o.score = r[2]; o.nodes = r[3]; return o;
    }
    /** So luong tim kiem (Lazy SMP). 1 = nhu ban dau. Nen de khoang (so nhan - 1), toi da 4. */
    private static int searchThreads = 1, curThreads = -1;
    private static synchronized void applyThreads(int n) { if (ok && n != curThreads) { nSetThreads(n); curThreads = n; } }
    public static void setThreads(int n) { searchThreads = Math.max(1, n); applyThreads(searchThreads); }
    /** Dung du so luong cho nuoc di that (ponder chi dung mot nua de may do nong). */
    public static void useFullThreads() { applyThreads(searchThreads); }
    /** Dat kich thuoc bang bam (MB, lam tron xuong luy thua 2). Goi 1 lan luc khoi dong, truoc khi tim kiem. */
    public static boolean setHashMB(int mb) { return ok && nSetHashMB(mb); }
    /** true (mac dinh): khong bat dau do sau moi neu du doan khong kip (thoi gian da dung + 1.6 x do sau truoc > 90% CAP). */
    public static void setPredict(boolean on) { if (ok) nSetPredict(on ? 1 : 0); }
    /** Goi y mac dinh theo so nhan cua may. */
    public static int defaultThreads() { return Math.max(1, Math.min(4, Runtime.getRuntime().availableProcessors() - 1)); }
    public static void clearHash() { if (ok) nTtClear(); }
    public static void clearHeuristics() { if (ok) nClearHeur(); }
    /** nd: 1 = che do ponder/khong lao hoa lich su; x, open, xs: bat/tat thanh phan danh gia (-1 = giu nguyen). */
    public static void setFlags(int nd, int x, int open, int xs) { if (ok) nSetFlags(nd, x, open, xs); }

    /**
     * Dung lich su lap nuoc. Goi add() cho TUNG vi tri tu luc bat dau van (vi tri 0) den vi tri hien tai,
     * theo thu tu; wasCapture = nuoc dan toi vi tri nay co an quan khong (vi tri 0: false).
     */
    public static final class RepBuilder {
        private final int[] h1 = new int[1100], h2 = new int[1100];
        private final byte[] chk = new byte[1100], cap = new byte[1100];
        private int count = 0;
        public RepBuilder add(String board, boolean redToMove, boolean wasCapture) {
            if (!ok || count >= 1090) { count = 2000; return this; }
            long[] pi = nPosInfo(board, redToMove);
            if (pi == null) { count = 2000; return this; }
            h1[count] = (int) pi[0]; h2[count] = (int) pi[1]; chk[count] = (byte) pi[2]; cap[count] = (byte) (wasCapture ? 1 : 0);
            count++; return this;
        }
        /** null neu loi / van qua dai (>900 nuoc) => khi do engine tu tat luat lap. */
        public Rep build() {
            if (count <= 0 || count > 901) return null;
            Rep r = new Rep(); r.n = count - 1; r.h1 = h1; r.h2 = h2; r.chk = chk; r.cap = cap; return r;
        }
    }

    // ======================= LUONG ENGINE RIENG + PONDER =======================
    // Moi tinh toan (search that, ponder) chay tuan tu tren 1 luong rieng co stack lon.
    private static final java.util.concurrent.ExecutorService EX =
        java.util.concurrent.Executors.newSingleThreadExecutor(new java.util.concurrent.ThreadFactory() {
            public Thread newThread(Runnable r) {
                Thread t = new Thread(null, r, "kami-engine", 16L * 1024 * 1024);
                t.setDaemon(true);
                return t;
            }
        });
    public static void submit(Runnable r) { EX.execute(r); }

    /** So nuoc doi thu duoc ponder cung luc (ban goc: 2, nang len 4). */
    public static int PONDER_N = 4;

    public static final class PonderHit { public int depth, move; public double score, ms; }

    private static final class Cand {
        String board, key; boolean red; int[] all;
        double ms, bs; boolean done; int bd, bm;
    }
    private static final java.util.concurrent.atomic.AtomicInteger gen = new java.util.concurrent.atomic.AtomicInteger();
    private static final java.util.ArrayList<Cand> cands = new java.util.ArrayList<Cand>();
    private static int pSlices = 0;
    private static double pPT = 0;

    /** Huy ponder dang chay va ngat luon search dang chay (goi duoc tu luong bat ky). */
    public static void ponderCancel() { gen.incrementAndGet(); stop(); }

    /** Huy het (van moi, undo...) va xoa ung vien ponder. */
    public static void abortAll() {
        ponderCancel();
        submit(new Runnable() { public void run() { cands.clear(); } });
    }

    private static String applyMv(String b, int mv) {
        char[] c = b.toCharArray(); int f = mv & 127, t = mv >> 7;
        c[t] = c[f]; c[f] = '.'; return new String(c);
    }
    private static Cand mkCand(String b, boolean red) {
        int[] all = legalMoves(b, red);
        if (all == null || all.length < 2) return null;
        Cand c = new Cand(); c.board = b; c.key = b; c.red = red; c.all = all; return c;
    }

    /** Lay goi y tu ponder cho vi tri 'board' (chi goi tren luong engine, ngay truoc khi search that). */
    public static PonderHit ponderTake(String board) {
        PonderHit h = null;
        for (int i = 0; i < cands.size(); i++) {
            Cand c = cands.get(i);
            if (c.key.equals(board)) { h = new PonderHit(); h.depth = c.bd; h.move = c.bm; h.score = c.bs; h.ms = c.ms; break; }
        }
        cands.clear();
        return h;
    }

    /**
     * Bat dau ponder luc den luot nguoi (DO). board: ban co hien tai; pm: nuoc doi thu du doan (ma Do se di);
     * bn: cac nuoc DO bi cam (lap/duoi); ply: so nuoc da di; maxD: tran do sau.
     */
    public static void ponderStart(final String board, final int pm, final int[] bn, final int ply, final int maxD) {
        if (!ok) return;
        final int id = gen.incrementAndGet();
        stop();
        submit(new Runnable() { public void run() { ponderInit(id, board, pm, bn, ply, maxD); } });
    }

    private static boolean banned(int[] bn, int m) {
        if (bn != null) for (int i = 0; i < bn.length; i++) if (bn[i] == m) return true;
        return false;
    }

    private static void ponderInit(int id, String b, int pm, int[] bn, int ply, int maxD) {
        if (id != gen.get()) return;
        cands.clear(); pSlices = 0; pPT = 0;
        try {
            boolean pmB = banned(bn, pm);
            Cand ca = pmB ? null : mkCand(applyMv(b, pm), false);
            if (ca != null) cands.add(ca);
            int[] leg = legalMoves(b, true);
            if (leg == null) return;
            java.util.ArrayList<Integer> L = new java.util.ArrayList<Integer>();
            for (int i = 0; i < leg.length; i++) { int m = leg[i]; if (m != pm && !banned(bn, m)) L.add(m); }
            if ((ca != null || pmB) && L.size() >= 2) {
                setFlags(1, -1, -1, -1);
                applyThreads(ponderWorkers());
                // tim them cac nuoc doi thu "kha di" nhat: moi lan 250ms/do sau 8, loai nuoc vua chon roi tim tiep
                while (cands.size() < PONDER_N && L.size() >= 2) {
                    if (id != gen.get()) return;
                    int[] arr = new int[L.size()];
                    for (int i = 0; i < arr.length; i++) arr[i] = L.get(i);
                    Result r2 = search(b, true, arr, null, 8, 250, 0, 0, 0.0, ply, null);
                    if (id != gen.get()) return;
                    if (r2 == null || r2.move == 0) break;
                    Cand cb = mkCand(applyMv(b, r2.move), false);
                    if (cb != null) cands.add(cb);
                    L.remove(Integer.valueOf(r2.move));
                }
            }
        } catch (Throwable t) { return; }
        if (cands.isEmpty() || id != gen.get()) return;
        pondRound(id, ply, maxD);
    }

    /** So worker ponder chay song song: toi da 4 va khong qua mot nua so nhan (8 nhan -> 4, 4 nhan -> 2). 0 = tu dong. */
    public static int ponderWorkersOverride = 0;
    public static int ponderWorkers() {
        if (ponderWorkersOverride > 0) return ponderWorkersOverride;
        return Math.max(1, Math.min(4, Runtime.getRuntime().availableProcessors() / 2));
    }
    /** So luong tim kiem dung cho nuoc di that (de hien thi). */
    public static int currentThreads() { return searchThreads; }

    private static final java.util.concurrent.ExecutorService PW =
        java.util.concurrent.Executors.newCachedThreadPool(new java.util.concurrent.ThreadFactory() {
            public Thread newThread(final Runnable r) {
                Thread t = new Thread(null, new Runnable() { public void run() {
                    // nice 8 (< 10 de khong bi chuyen vao nhom nen cua Android): nhuong CPU cho giao dien khi tranh chap
                    try { android.os.Process.setThreadPriority(8); } catch (Throwable e) { }
                    r.run();
                } }, "kami-ponder", 4L * 1024 * 1024);
                t.setDaemon(true);
                return t;
            }
        });
    private static int pRot = 0;

    // Moi VONG 200ms: cac worker ponder tim song song, moi worker 1 ung vien (1 luong).
    //  - worker 1 luon la nuoc du doan chinh (ung vien dau);
    //  - cac worker con lai luan phien qua cac ung vien con lai.
    //  - chi co 1 worker: nuoc du doan chinh la chinh, sau 3s cu 3 vong nhuong 1 vong cho ung vien khac.
    private static void pondRound(final int id, final int ply, final int maxD) {
        if (id != gen.get()) return;
        if (++pSlices > 260) return;
        final int n = cands.size();
        if (n == 0) return;
        java.util.ArrayList<Cand> alive = new java.util.ArrayList<Cand>();
        for (int i = 0; i < n; i++) if (!cands.get(i).done) alive.add(cands.get(i));
        if (alive.isEmpty()) return;
        int W = Math.max(1, Math.min(ponderWorkers(), alive.size()));
        final java.util.ArrayList<Cand> pick = new java.util.ArrayList<Cand>();
        if (W == 1) {
            Cand c = alive.get(0);
            if (n > 1 && pPT > 3000 && pSlices % 3 == 0) {
                Cand want = cands.get(1 + ((pSlices / 3) % (n - 1)));
                if (!want.done) c = want;
            }
            pick.add(c);
        } else {
            Cand first = alive.get(0);
            pick.add(first);
            java.util.ArrayList<Cand> others = new java.util.ArrayList<Cand>(alive);
            others.remove(0);
            for (int i = 0; i < W - 1 && !others.isEmpty(); i++) pick.add(others.get((pRot + i) % others.size()));
            pRot += W - 1;
        }
        final int m = pick.size();
        final Result[] res = new Result[m];
        final java.util.concurrent.CountDownLatch latch = new java.util.concurrent.CountDownLatch(m);
        long t0 = System.nanoTime();
        try {
            setFlags(1, -1, -1, -1);
            resetStop();
            // ponderCancel() = gen++ roi stop(): neu no den truoc resetStop() thi co dung bi xoa; kiem tra lai gen o day de khong chay nhat 200ms thua
            if (id != gen.get()) return;
            for (int i = 0; i < m; i++) {
                final int wi = i; final Cand c = pick.get(i);
                PW.execute(new Runnable() { public void run() {
                    try { res[wi] = searchW(wi + 1, c.board, c.red, c.all, maxD, 200, ply + 1); }
                    catch (Throwable t) { }
                    finally { latch.countDown(); }
                } });
            }
            try { latch.await(); } catch (InterruptedException e) { }
        } catch (Throwable t) { return; }
        if (id != gen.get()) return;
        double dt = (System.nanoTime() - t0) / 1e6;
        pPT += dt;
        for (int i = 0; i < m; i++) {
            Cand c = pick.get(i); Result r = res[i];
            c.ms += dt;
            if (r != null && r.move != 0 && !r.only && r.depth >= c.bd) { c.bd = r.depth; c.bm = r.move; c.bs = r.score; }
            if (r != null && (r.only || r.depth >= maxD)) c.done = true;
        }
        boolean all = true;
        for (int i = 0; i < cands.size(); i++) if (!cands.get(i).done) all = false;
        if (all) return;
        submit(new Runnable() { public void run() { pondRound(id, ply, maxD); } });
    }

    private static native double[] nSearchW(int wid, String board, boolean red, int[] moves, int maxD, int capMs, int ply);
    private static native void nResetStop();
    private static native long[] nPosInfo(String board, boolean red);
    // ---- Book khai cuoc tinh trong C++: nap tung phan ct_book1..4 (chuoi trong BKD[k]='...'), tra cuu khoa -> "ma:trongso,..." ----
    public static boolean bkLoad(int part, String data) { if (!ok) return false; try { return nBkLoad(part, data); } catch (Throwable t) { return false; } }
    public static boolean bkReady() { if (!ok) return false; try { return nBkReady(); } catch (Throwable t) { return false; } }
    public static String bkGet(String key) { if (!ok) return null; try { return nBkGet(key); } catch (Throwable t) { return null; } }
    private static native boolean nBkLoad(int part, String data);
    private static native boolean nBkReady();
    private static native String nBkGet(String key);
    // ---- NNUE: mang nhung san trong .so (nnue_net.inc); co the nap mang khac (tep KNN1) hoac bat/tat luc chay ----
    public static String nnueInfo() { if (!ok) return "NNUE: engine chua nap"; try { return nNnueInfo(); } catch (Throwable t) { return "NNUE: .so cu (chua ho tro)"; } }
    /** on: 1 bat, 0 tat, -1 giu nguyen; mixPct: 0..200, -1 giu nguyen (tuyet doi: tron voi HCE; phan du: he so cong). Tra ve false neu dang tim kiem/ponder (khong doi gi). */
    public static boolean nnueSet(int on, int mixPct) { if (!ok) return false; try { return nNnueSet(on, mixPct); } catch (Throwable t) { return false; } }
    public static boolean nnueLoad(byte[] knn1) { if (!ok) return false; try { return nNnueLoad(knn1); } catch (Throwable t) { return false; } }
    private static native String nNnueInfo();
    private static native boolean nNnueSet(int on, int mix);
    private static native boolean nNnueLoad(byte[] data);
    private static native void nInit();
    private static native void nSetFlags(int nd, int x, int open, int xs);
    private static native void nTtClear();
    private static native void nClearHeur();
    private static native void nStop();
    private static native void nSetThreads(int n);
    private static native void nSetPredict(int on);
    private static native boolean nSetHashMB(int mb);
    private static native double[] nSearch(String board, boolean red, int[] moves, int[] pen, int maxD, int capMs, int d0,
                                           int hmv, double hsc, int ply, int repN, int[] rh, int[] rh2, byte[] rch, byte[] rcp);
    private static native boolean nMoveSafe(String board, boolean red, int mv, int capMs, int ply,
                                             int repN, int[] rh, int[] rh2, byte[] rch, byte[] rcp);
    private static native int[] nLegal(String board, boolean red);
    private static native long nPerft(String board, boolean red, int d);
    private static native double nEval(String board, boolean red, int ply, int chk);
    private static native double nEvalRed(String board, int ply);
}
