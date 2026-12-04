#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "clinic/core/IClock.hpp"
#include "clinic/notifications/AppointmentEvents.hpp"
#include "clinic/notifications/Notification.hpp"

namespace clinic::notifications {

using SenderFactoryFn = std::function<std::unique_ptr<INotificationSender>(const std::string&)>;

class NotificationService : public IAppointmentObserver {
 public:
  NotificationService(INotificationRepository& repo, const core::IClock& clock,
                      SenderFactoryFn sender_factory = nullptr);

  void onAppointmentEvent(const AppointmentEvent& event) override;
  NotificationLog sendNotification(const std::string& channel, const std::string& recipient,
                                   const std::string& subject, const std::string& message);
  std::vector<NotificationLog> listLogs(const std::string& recipient = "") const;

 private:
  INotificationRepository& repo_;
  const core::IClock& clock_;
  SenderFactoryFn sender_factory_;
};

}  // namespace clinic::notifications
