import com.logan.matrixremote.RotationQueue;
import java.util.*;

public class RotationQueueTest {
    public static void main(String[] args) {
        String[][] games={{"PHI","DAL"},{"KC","BUF"},{"DET","GB"}};
        check(RotationQueue.favorites(games,Set.of("PHI","BUF")).equals(List.of(0,1)),"multiple favorites");
        check(RotationQueue.favorites(games,Set.of("PHI","DAL")).equals(List.of(0)),"deduplicate matchup");
        check(RotationQueue.favorites(games,Set.of()).isEmpty(),"empty selection");
        check(RotationQueue.favorites(games,Set.of("SEA")).isEmpty(),"no matching game");
        check(RotationQueue.next(List.of(0,2),2)==0,"wrap around");
        check(RotationQueue.next(List.of(0,2),1)==0,"removed current game");
        check(RotationQueue.next(List.of(2),2)==2,"single game");
        check(RotationQueue.next(List.of(),0)==-1,"empty queue");
        System.out.println("8 rotation checks passed");
    }
    private static void check(boolean condition,String name) {
        if(!condition) throw new AssertionError(name);
    }
}
