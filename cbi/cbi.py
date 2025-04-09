#! /usr/bin/env python3

from collections import defaultdict
import itertools
from pathlib import Path
from typing import Dict, Iterable, List, Set
from cbi.data_format import (
    CBILog,
    ObservationStatus,
    Predicate,
    PredicateInfo,
    PredicateType,
    Report,
)
from cbi.utils import get_logs

# helper function
def update_status(current: ObservationStatus, observed_value: bool) -> ObservationStatus:
    if current == ObservationStatus.NEVER:
        return ObservationStatus.ONLY_TRUE if observed_value else ObservationStatus.ONLY_FALSE
    elif current == ObservationStatus.ONLY_TRUE:
        return ObservationStatus.BOTH if not observed_value else ObservationStatus.ONLY_TRUE
    elif current == ObservationStatus.ONLY_FALSE:
        return ObservationStatus.BOTH if observed_value else ObservationStatus.ONLY_FALSE
    else:
        return ObservationStatus.BOTH


def collect_observations(log: CBILog) -> Dict[Predicate, ObservationStatus]:
    """
    Traverse the CBILog and collect observation status for each predicate.

    NOTE: If you find a `Predicate(line=3, column=5, pred_type="BranchTrue")`
    in the log, then you have observed it as True,
    further it also means you've observed is complement:
    `Predicate(line=3, column=5, pred_type="BranchFalse")` as False.

    :param log: the log
    :return: a dictionary of predicates and their observation status.
    """
    observations: Dict[Predicate, ObservationStatus] = defaultdict(
        lambda: ObservationStatus.NEVER
    )

    """
    TODO: Add your code here

    Hint: The PredicateType.alternatives will come in handy.
    """
    entries = log.entries if hasattr(log, "entries") else log

    for entry in entries:
        if entry.kind == "branch":
            pred_true = Predicate(entry.line, entry.column, PredicateType.BRANCH_TRUE)
            pred_false = Predicate(entry.line, entry.column, PredicateType.BRANCH_FALSE)
            if entry.value:
                observations[pred_true] = update_status(observations[pred_true], True)
                observations[pred_false] = update_status(observations[pred_false], False)
            else:
                observations[pred_true] = update_status(observations[pred_true], False)
                observations[pred_false] = update_status(observations[pred_false], True)
        elif entry.kind == "return":
            pos_pred = Predicate(entry.line, entry.column, PredicateType.RETURN_POSITIVE)
            observations[pos_pred] = update_status(observations[pos_pred], entry.value > 0)
            
            zero_pred = Predicate(entry.line, entry.column, PredicateType.RETURN_ZERO)
            observations[zero_pred] = update_status(observations[zero_pred], entry.value == 0)
            
            neg_pred = Predicate(entry.line, entry.column, PredicateType.RETURN_NEGATIVE)
            observations[neg_pred] = update_status(observations[neg_pred], entry.value < 0)
        else:
            # Ignore other kinds of entries.
            continue


    return observations


def collect_all_predicates(logs: Iterable[CBILog]) -> Set[Predicate]:
    """
    Collect all predicates from the logs.

    :param logs: Collection of CBILogs
    :return: Set of all predicates found across all logs.
    """
    predicates = set()
    # for debugging
    # count = 0

    for log in logs:
        entries = log.entries if hasattr(log, "entries") else log
        # for debugging
        # count += len(entries)
        for entry in entries:
            if entry.kind == "branch":
                predicates.add(Predicate(entry.line, entry.column, PredicateType.BRANCH_TRUE))
                predicates.add(Predicate(entry.line, entry.column, PredicateType.BRANCH_FALSE))
            elif entry.kind == "return":
                predicates.add(Predicate(entry.line, entry.column, PredicateType.RETURN_POSITIVE))
                predicates.add(Predicate(entry.line, entry.column, PredicateType.RETURN_ZERO))
                predicates.add(Predicate(entry.line, entry.column, PredicateType.RETURN_NEGATIVE))
            else:
                continue
    # for debugging
    # print(f"DEBUG INFO: Processed a total of {count} entries across logs, found {len(predicates)} predicates.")
    return predicates


def cbi(success_logs: List[CBILog], failure_logs: List[CBILog]) -> Report:
    """
    Compute the CBI report.

    :param success_logs: logs of successful runs
    :param failure_logs: logs of failing runs
    :return: the report
    """
    all_predicates = collect_all_predicates(itertools.chain(success_logs, failure_logs))

    predicate_infos: Dict[Predicate, PredicateInfo] = {
        pred: PredicateInfo(pred) for pred in all_predicates
    }

    # process successful logs
    for log in success_logs:
        observations = collect_observations(log)
        for pred in all_predicates:
            status = observations.get(pred, ObservationStatus.NEVER)
            if status != ObservationStatus.NEVER:
                predicate_infos[pred].s_obs += 1
            if status in (ObservationStatus.ONLY_TRUE, ObservationStatus.BOTH):
                predicate_infos[pred].s += 1

    # process failure logs
    for log in failure_logs:
        observations = collect_observations(log)
        for pred in all_predicates:
            status = observations.get(pred, ObservationStatus.NEVER)
            if status != ObservationStatus.NEVER:
                predicate_infos[pred].f_obs += 1
            if status in (ObservationStatus.ONLY_TRUE, ObservationStatus.BOTH):
                predicate_infos[pred].f += 1

    # Finally, create a report and return it.
    report = Report(predicate_info_list=list(predicate_infos.values()))
    return report
