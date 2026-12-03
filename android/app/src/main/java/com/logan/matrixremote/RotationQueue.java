package com.logan.matrixremote;

import java.util.ArrayList;
import java.util.List;
import java.util.Set;

/** One entry per game, even when both teams are favorites. */
public final class RotationQueue {
    public static List<Integer> favorites(String[][] teams, Set<String> favorites) {
        List<Integer> result = new ArrayList<>();
        for (int i = 0; i < teams.length; i++) {
            if (favorites.contains(teams[i][0]) || favorites.contains(teams[i][1])) result.add(i);
        }
        return result;
    }
    public static int next(List<Integer> queue, int current) {
        if (queue.isEmpty()) return -1;
        return queue.get((queue.indexOf(current) + 1) % queue.size());
    }
}
