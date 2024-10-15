<wordlist-result-options-timelines>
   <external-text text="wl_result_timelines"/>
   <ui-switch name="showtimelines"
         inline=1
         label-id="showTimelines"
         disabled={!store.areTimelinesAvailable()}
         riot-value={store.areTimelinesDisplayed()}
         on-change={onShowtimelinesChange}
         class="lever-right mt-4"></ui-switch>
   <div if={!store.areTimelinesAvailable()}
         class="grey-text">
      {_("timelinesdDisabledWarning")}
   </div>
   <div if={store.areTimelinesDisplayed()}
         class="pl-8">
      <ui-checkbox label-id="showAbsFreq"
            checked={data.showtimelineabs}
            on-change={onShowtimelineabsChange}></ui-checkbox>
      <ui-select if={corpus.diachronic.length > 1}
            name="diaattr"
            riot-value={data.diaattr}
            options={corpus.diachronic}
            label={_("period")}
            inline={true}
            on-change={onDiaattrChange}></ui-select>
      <ui-slider name="threshold"
            riot-value={data.timelinesthreshold}
            label={_("threshold")}
            left-label="0%"
            right-label="100%"
            disabled={data.clustercolls == 0}
            tooltip="t_id:wl_r_timelinesthreshold"
            min="0"
            max="100"
            step="1"
            on-change={changeThresholdChange}></ui-slider>
     </div>

   <script>
      this.mixin("feature-child")

      onShowtimelinesChange(showtimelines){
         this.store.changeShowtimelines(showtimelines)
      }

      onDiaattrChange(diaattr){
         this.store.changeDiaattr(diaattr)
      }

      onShowtimelineabsChange(showtimelineabs){
         this.store.changeShowtimelineabs(showtimelineabs)
      }

      changeThresholdChange(threshold){
         this.store.changeTimelinesthreshold(threshold)
      }
   </script>
</wordlist-result-options-timelines>
